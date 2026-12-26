// DirectSound replaced at its API boundary.
//
// Every DirectSound function the game and its libraries call from outside the library (found by
// scanning the XBE, from the XBE) is redirected here with the same stdcall prototype. Buffers and streams
// become voices of the software mixer (audio_mixer.cpp), which plays through XAudio2.

#include "pc/dsound_hle.h"

#include <windows.h>
#include <intrin.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <mutex>

#include "pc/audio_3d.h"
#include "pc/audio_mixer.h"
#include "pc/exec_memory.h"
#include "pc/hle_patches.h"
#include "pc/log.h"
#include "pc/profile.h"
#include "pc/xbox_thread.h"
#include "pc/xbox_types.h"

namespace xport::pc {
namespace {

using HRESULT32 = int32_t;
constexpr HRESULT32 kOk = 0;
constexpr HRESULT32 kFail = static_cast<HRESULT32>(0x80004005);
constexpr HRESULT32 kInvalidCall = static_cast<HRESULT32>(0x88780032);
constexpr uint32_t kPacketPending = 0x8000000A;
constexpr uint32_t kPacketFlushed = 0x80004004;

constexpr uint32_t kPlayLooping = 0x1;
constexpr uint32_t kPlayFromStart = 0x2;
constexpr uint32_t kStopExEnvelope = 0x1;
constexpr uint32_t kStopExReleaseWaveform = 0x2;
constexpr uint32_t kFlushExAsync = 0x1;
constexpr uint32_t kFlushExEnvelope = 0x4;  // XACT passes ASYNC | ENVELOPE (5) where it stops buffers with 3
constexpr uint32_t kStatusPlaying = 0x1;
constexpr uint32_t kStatusPaused = 0x2;
constexpr uint32_t kStatusLooping = 0x4;
constexpr uint32_t kLockFromWriteCursor = 0x1;
constexpr uint32_t kLockEntireBuffer = 0x2;
constexpr uint32_t kXmoAcceptInputData = 0x1;  // DSSTREAMSTATUS_READY
constexpr uint32_t kStreamPlaying = 0x10000;
constexpr uint32_t kStreamPaused = 0x20000;
constexpr uint32_t kStreamStarved = 0x40000;
constexpr uint32_t kStreamEnvelope = 0x80000;

#pragma pack(push, 1)
struct XDsBufferDesc {
    uint32_t size;
    uint32_t flags;
    uint32_t buffer_bytes;
    uint32_t format;  // XWaveFormat*
    uint32_t mix_bins;
    uint32_t input_mix_bin;
};
struct XDsStreamDesc {
    uint32_t flags;
    uint32_t max_attached_packets;
    uint32_t format;
    uint32_t callback;
    uint32_t context;
    uint32_t mix_bins;
};
struct XDsMixBins {
    uint32_t count;
    uint32_t pairs;  // {DWORD bin; LONG volume}[count]
};
struct XDs3dBuffer {  // DS3DBUFFER
    uint32_t size;
    float position[3];
    float velocity[3];
    uint32_t inside_cone_angle, outside_cone_angle;  // the game leaves the cone empty: not emulated
    float cone_orientation[3];
    int32_t cone_outside_volume;
    float min_distance, max_distance;
    uint32_t mode;
    float distance_factor, rolloff_factor, doppler_factor;
};
#pragma pack(pop)

// Objects handed to the game. The vtable comes first: IUnknown for DirectSound and buffers, XMediaObject for
// streams (whose Process/GetStatus/Flush the libraries call through it).
struct DsObject {
    const void* const* vtable;
    uint32_t references;
    Voice* voice;
};

DsObject g_direct_sound{};
const XWaveFormat kDefaultFormat{1, 2, 48000, 192000, 4, 16, 0};

Voice* voice_of(uint32_t object) {
    if (const uint32_t owner = another_thread_at_dispatch()) {
        profile_exclusion_break("DirectSound", address_of(_ReturnAddress()), owner);
    }
    return object ? guest<DsObject>(object)->voice : nullptr;
}

void apply_format(Voice& voice, uint32_t format_address) {
    voice.format = format_address ? *guest<XWaveFormat>(format_address) : kDefaultFormat;
    voice.pitch = pitch_for_rate(voice.format.samples_per_second);
    voice.decoded_block = -1;
    // Every distinct format once, whatever the order (a wrong format plays as noise).
    static std::vector<XWaveFormat> seen;
    const bool is_new = std::none_of(seen.begin(), seen.end(), [&](const XWaveFormat& format) {
        return std::memcmp(&format, &voice.format, sizeof(format)) == 0;
    });
    if (is_new) seen.push_back(voice.format);
    static uint32_t logged = 0;
    if (is_new || logged++ < 60) {
        log_line("dsound: voice %p format tag %X, %u channels, %u Hz, %u bits, block %u", static_cast<void*>(&voice),
                 voice.format.format_tag, voice.format.channels, voice.format.samples_per_second,
                 voice.format.bits_per_sample, voice.format.block_align);
    }
}

void apply_mix_bins(Voice& voice, uint32_t mix_bins_address, bool routing) {
    if (!mix_bins_address) return;
    // A voice created without mix bins gets them from its first SetMixBinVolumes: XACT pans its voices that way,
    // and without a routing they played at full level in the middle.
    if (!routing && voice.mix_bin_count == 0) routing = true;
    const XDsMixBins& bins = *guest<XDsMixBins>(mix_bins_address);
    const uint32_t count = std::min<uint32_t>(bins.count, 8);
    for (uint32_t i = 0; i < count; ++i) {
        const uint32_t bin = guest<uint32_t>(bins.pairs)[i * 2];
        const int32_t volume = static_cast<int32_t>(guest<uint32_t>(bins.pairs)[i * 2 + 1]);
        if (routing) voice.mix_bins[i] = bin;
        if (bin < 32) voice.mix_bin_volumes[bin] = volume;
    }
    if (routing) voice.mix_bin_count = static_cast<int32_t>(count);
    static uint32_t logged = 0;
    if (logged++ < 40) {
        std::string list;
        for (uint32_t i = 0; i < count; ++i) {
            char entry[32];
            std::snprintf(entry, sizeof(entry), " %u:%d", guest<uint32_t>(bins.pairs)[i * 2],
                          static_cast<int32_t>(guest<uint32_t>(bins.pairs)[i * 2 + 1]));
            list += entry;
        }
        log_line("dsound: voice %p %s mix bins (%u channels):%s", static_cast<void*>(&voice),
                 routing ? "routes to" : "volumes", voice.format.channels, list.c_str());
    }
}

uint32_t buffer_play_cursor(const Voice& voice) {
    return voice.play_start + frames_to_bytes(voice, static_cast<uint32_t>(voice.position));
}

// --- IUnknown for DirectSound and buffers ---

HRESULT32 __stdcall QueryInterface(uint32_t, uint32_t, uint32_t* out) {
    if (out) *out = 0;
    return static_cast<HRESULT32>(0x80004002);  // E_NOINTERFACE
}

uint32_t __stdcall DirectSoundAddRef(uint32_t self) { return ++guest<DsObject>(self)->references; }
uint32_t __stdcall DirectSoundRelease(uint32_t self) {
    DsObject* object = guest<DsObject>(self);
    return object->references ? --object->references : 0;  // the device lives as long as the game
}

uint32_t __stdcall BufferAddRef(uint32_t self) { return ++guest<DsObject>(self)->references; }
uint32_t __stdcall BufferRelease(uint32_t self) {
    GameLock lock(audio_lock());
    DsObject* object = guest<DsObject>(self);
    if (--object->references) return object->references;
    destroy_voice(object->voice);
    delete object;
    return 0;
}

const void* const kDirectSoundVtable[] = {reinterpret_cast<const void*>(&QueryInterface),
                                          reinterpret_cast<const void*>(&DirectSoundAddRef),
                                          reinterpret_cast<const void*>(&DirectSoundRelease)};
const void* const kBufferVtable[] = {reinterpret_cast<const void*>(&QueryInterface),
                                     reinterpret_cast<const void*>(&BufferAddRef),
                                     reinterpret_cast<const void*>(&BufferRelease)};

// --- streams (XMediaObject) ---

using StreamCallback = void(__stdcall*)(uint32_t stream_context, uint32_t packet_context, uint32_t status);

// Without the audio lock: a callback may call DirectSound again.
void run_stream_callbacks(const std::vector<CompletedPacket>& completed) {
    for (const CompletedPacket& packet : completed) {
        reinterpret_cast<StreamCallback>(static_cast<uintptr_t>(packet.callback))(packet.stream_context,
                                                                                  packet.packet_context, packet.status);
    }
}

// Streams holding packets given to them after an asynchronous flush stopped them (StreamProcess): handed back as
// played at the next DirectSoundDoWork.
std::vector<Voice*> g_holding;

// Returns the stream's callbacks still to run, the ones the mixer queued for DirectSoundDoWork included: on the Xbox
// a flush hands every packet back before it returns, and XACT frees what the callback context points to right
// after releasing its stream, so a callback left for DirectSoundDoWork would reach freed memory.
std::vector<CompletedPacket> flush_stream(Voice& voice) {
    for (const StreamPacket& packet : voice.packets) complete_packet(voice, packet, kPacketFlushed);
    for (const StreamPacket& packet : voice.handed_back) complete_packet(voice, packet, kPacketFlushed);
    voice.packets.clear();
    voice.handed_back.clear();
    voice.stream_fraction = 0;
    voice.decoded_block = -1;
    voice.envelope_stage = EnvelopeStage::kOff;
    voice.playing = false;
    voice.paused = false;  // see finish_release
    voice.end_of_stream = false;
    voice.stream_fed = false;
    return take_completed_packets(voice);
}

uint32_t __stdcall StreamAddRef(uint32_t self) { return ++guest<DsObject>(self)->references; }
uint32_t __stdcall StreamRelease(uint32_t self) {
    DsObject* object = guest<DsObject>(self);
    std::vector<CompletedPacket> callbacks;
    {
        GameLock lock(audio_lock());
        if (--object->references) return object->references;
        callbacks = flush_stream(*object->voice);
        g_holding.erase(std::remove(g_holding.begin(), g_holding.end(), object->voice), g_holding.end());
    }
    run_stream_callbacks(callbacks);  // while the stream still exists, as on the Xbox
    GameLock lock(audio_lock());
    destroy_voice(object->voice);
    delete object;
    return 0;
}

HRESULT32 __stdcall StreamGetInfo(uint32_t self, uint32_t* info) {
    constexpr uint32_t kFixedPacketAlignment = 0x2;
    GameLock lock(audio_lock());
    const Voice* voice = voice_of(self);
    info[0] = kFixedPacketAlignment;
    info[1] = std::max<uint32_t>(1, voice->format.block_align);
    info[2] = 0;
    info[3] = 0;
    return kOk;
}

HRESULT32 __stdcall StreamGetStatus(uint32_t self, uint32_t* status) {
    GameLock lock(audio_lock());
    const Voice* voice = voice_of(self);
    *status = voice->packets.size() < std::max<uint32_t>(1, voice->max_attached_packets) ? kXmoAcceptInputData : 0;
    // XACT and the game's music player both take a stream without PLAYING as finished: XACT restarted its music
    // over and over, and a stopped track kept playing.
    if (voice->playing) *status |= kStreamPlaying;
    if (voice->paused) *status |= kStreamPaused;
    if (voice->playing && voice->packets.empty()) *status |= kStreamStarved;
    if (voice->envelope_stage == EnvelopeStage::kRelease) *status |= kStreamEnvelope;
    return kOk;
}

HRESULT32 __stdcall StreamProcess(uint32_t self, const XMediaPacket* input, const XMediaPacket* /*output*/) {
    if (!input) return kInvalidCall;
    GameLock lock(audio_lock());
    Voice* voice = voice_of(self);
    if (input->completed_size) *guest<uint32_t>(input->completed_size) = 0;
    if (input->status) *guest<uint32_t>(input->status) = kPacketPending;
    if (voice->stopped_by_flush) {
        static uint32_t logged = 0;
        if (logged++ < 10) log_line("dsound: stream %p stopped by a flush: packet held", static_cast<void*>(voice));
        // Held, not handed back now: a packet free again at once made XACT decode the next one, in Midnight Club 3
        // the rest of the song in a row on the game's thread. Handed back as played at the next DirectSoundDoWork:
        // XACT gives the stream's voice back only once no packet is pending, so a packet held until the stream was set
        // up again lost a voice at every sound stopped, and in Midnight Club 3 a voice line took the music's.
        voice->handed_back.push_back(StreamPacket{*input, 0});
        if (std::find(g_holding.begin(), g_holding.end(), voice) == g_holding.end()) g_holding.push_back(voice);
        return kOk;
    }
    // The world keeps to a scene's sound: one 48 kHz stereo stream with all of it (the first scenes), or a mono one for
    // each line of speech. The rest is 16 kHz stereo (music, the city).
    if (voice->packets.empty() && (voice->format.samples_per_second == 48000 || voice->format.channels == 1)) hle_scene_sound_starts();
    voice->packets.push_back(StreamPacket{*input, 0});
    voice->playing = true;
    voice->stream_fed = true;
    return kOk;
}

// The stream is being set up for new sound: it may play again after an asynchronous flush stopped it.
void restart_stream(Voice& voice) {
    voice.stopped_by_flush = false;
    for (const StreamPacket& packet : voice.handed_back) complete_packet(voice, packet, kPacketFlushed);
    voice.handed_back.clear();
}

// No more data: the stream stops once its packets have played instead of starving.
HRESULT32 __stdcall StreamDiscontinuity(uint32_t self) {
    GameLock lock(audio_lock());
    Voice* voice = voice_of(self);
    if (stops_at_discontinuity(*voice)) {
        voice->playing = false;
    } else {
        voice->end_of_stream = true;
        voice->playing = true;
    }
    return kOk;
}

HRESULT32 __stdcall StreamFlush(uint32_t self) {
    std::vector<CompletedPacket> callbacks;
    {
        GameLock lock(audio_lock());
        callbacks = flush_stream(*voice_of(self));
    }
    run_stream_callbacks(callbacks);
    return kOk;
}

const void* const kStreamVtable[] = {
    reinterpret_cast<const void*>(&StreamAddRef),       reinterpret_cast<const void*>(&StreamRelease),
    reinterpret_cast<const void*>(&StreamGetInfo),      reinterpret_cast<const void*>(&StreamGetStatus),
    reinterpret_cast<const void*>(&StreamProcess),      reinterpret_cast<const void*>(&StreamDiscontinuity),
    reinterpret_cast<const void*>(&StreamFlush)};

// --- global functions ---

HRESULT32 __stdcall DirectSoundCreate(uint32_t /*guid*/, uint32_t* direct_sound, uint32_t /*outer*/) {
    static std::once_flag once;
    std::call_once(once, [] {
        start_audio_output();
        g_direct_sound.vtable = kDirectSoundVtable;
    });
    ++g_direct_sound.references;
    *direct_sound = address_of(&g_direct_sound);
    return kOk;
}

HRESULT32 create_stream(const XDsStreamDesc* desc, uint32_t* stream) {
    GameLock lock(audio_lock());
    auto* object = new DsObject{kStreamVtable, 1, create_voice(true)};
    object->voice->create_flags = desc->flags;
    apply_format(*object->voice, desc->format);
    object->voice->max_attached_packets = desc->max_attached_packets;
    object->voice->callback = desc->callback;
    object->voice->callback_context = desc->context;
    apply_mix_bins(*object->voice, desc->mix_bins, true);
    *stream = address_of(object);
    return kOk;
}

HRESULT32 __stdcall DirectSoundCreateStream(const XDsStreamDesc* desc, uint32_t* stream) {
    uint32_t direct_sound = 0;
    DirectSoundCreate(0, &direct_sound, 0);
    return create_stream(desc, stream);
}

// Delivers stream packet callbacks on the calling game thread, as the Xbox does from its DirectSound work.
void __stdcall DirectSoundDoWork() {
    std::vector<CompletedPacket> completed;
    {
        GameLock lock(audio_lock());
        for (Voice* voice : g_holding) {  // restart_stream may have handed them back already
            for (const StreamPacket& packet : voice->handed_back) complete_packet(*voice, packet, kStatusSuccess);
            voice->handed_back.clear();
        }
        g_holding.clear();
        completed = take_completed_packets();
    }
    run_stream_callbacks(completed);
}

// --- IDirectSound ---

HRESULT32 __stdcall DsGetCaps(uint32_t, uint32_t* caps) {
    caps[0] = 256;   // free 2D voices
    caps[1] = 64;    // free 3D voices
    caps[2] = 2047;  // free buffer SGEs
    caps[3] = 0;     // memory allocated
    return kOk;
}

// The effects image (dsstdfx.bin) would be loaded into the audio DSPs. Effects are not emulated: the game gets a
// description with zeroed state blocks it may write parameters into.
HRESULT32 __stdcall DsDownloadEffectsImage(uint32_t, uint32_t, uint32_t size, uint32_t, uint32_t* image_desc) {
    constexpr uint32_t kEffects = 32;
    constexpr uint32_t kStateBytes = 0x1000;
    if (image_desc) {
        // DSEFFECTIMAGEDESC: count, scratch size, then 8 dwords per effect (code, state, Y memory, scratch).
        static std::vector<uint32_t> desc(2 + kEffects * 8);
        static std::vector<uint8_t> state(kEffects * kStateBytes);
        desc[0] = kEffects;
        for (uint32_t i = 0; i < kEffects; ++i) {
            desc[2 + i * 8 + 2] = address_of(state.data() + i * kStateBytes);
            desc[2 + i * 8 + 3] = kStateBytes;
        }
        *image_desc = address_of(desc.data());
    }
    log_line("dsound: effects image of %u bytes accepted (effects are not emulated)", size);
    return kOk;
}

HRESULT32 __stdcall DsSetEffectData(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t) { return kOk; }
HRESULT32 __stdcall DsEnableHeadphones(uint32_t, uint32_t) { return kOk; }
HRESULT32 __stdcall DsSetMixBinHeadroom(uint32_t, uint32_t bin, uint32_t headroom) {
    static uint32_t logged = 0;
    if (logged++ < 40) log_line("dsound: mix bin %u headroom %u", bin, headroom);
    return kOk;
}
HRESULT32 __stdcall DsCommitDeferredSettings(uint32_t) { return kOk; }
HRESULT32 __stdcall DsSetI3DL2Listener(uint32_t, uint32_t, uint32_t) { return kOk; }

HRESULT32 __stdcall DsGetOutputLevels(uint32_t, uint32_t* levels, uint32_t) {
    if (levels) std::memset(levels, 0, 16 * sizeof(uint32_t));
    return kOk;
}

HRESULT32 __stdcall DsCreateSoundBuffer(uint32_t, const XDsBufferDesc* desc, uint32_t* buffer, uint32_t) {
    GameLock lock(audio_lock());
    auto* object = new DsObject{kBufferVtable, 1, create_voice(false)};
    Voice& voice = *object->voice;
    voice.create_flags = desc->flags;
    static uint32_t logged = 0;
    if (logged++ < 30) {
        log_line("dsound: create buffer %p: size %u flags %08X bytes %u format %08X mix bins %08X input %08X",
                 static_cast<void*>(&voice), desc->size, desc->flags, desc->buffer_bytes, desc->format, desc->mix_bins,
                 desc->input_mix_bin);
    }
    apply_format(voice, desc->format);
    if (desc->buffer_bytes) {
        voice.owned_data.assign(desc->buffer_bytes, 0);
        voice.data = voice.owned_data.data();
        voice.size = desc->buffer_bytes;
    }
    apply_mix_bins(voice, desc->mix_bins, true);
    *buffer = address_of(object);
    return kOk;
}

HRESULT32 __stdcall DsCreateSoundStream(uint32_t, const XDsStreamDesc* desc, uint32_t* stream, uint32_t) {
    return create_stream(desc, stream);
}

// --- voice parameters, shared by buffers and streams ---

HRESULT32 __stdcall VoiceSetVolume(uint32_t self, int32_t volume) {
    GameLock lock(audio_lock());
    voice_of(self)->volume = volume;
    return kOk;
}

HRESULT32 __stdcall VoiceSetPitch(uint32_t self, int32_t pitch) {
    GameLock lock(audio_lock());
    voice_of(self)->pitch = pitch;
    return kOk;
}

HRESULT32 __stdcall VoiceSetFrequency(uint32_t self, uint32_t frequency) {
    GameLock lock(audio_lock());
    Voice* voice = voice_of(self);
    voice->pitch = pitch_for_rate(frequency ? frequency : voice->format.samples_per_second);
    return kOk;
}

// DSVOICEPROPS: what the voice is actually playing with (XACT reads it back to adjust volumes).
struct XDsVoiceProps {
    uint32_t mix_bin_count;
    struct {
        uint32_t mix_bin;
        int32_t volume;
    } mix_bins[8];
    int32_t pitch;
    int32_t i3dl2_direct_volume;
    int32_t i3dl2_room_volume;
};

HRESULT32 __stdcall VoiceGetVoiceProperties(uint32_t self, XDsVoiceProps* props) {
    GameLock lock(audio_lock());
    const Voice* voice = voice_of(self);
    std::memset(props, 0, sizeof(*props));
    props->mix_bin_count = static_cast<uint32_t>(std::clamp(voice->mix_bin_count, 0, 8));
    for (uint32_t i = 0; i < props->mix_bin_count; ++i) {
        const uint32_t bin = voice->mix_bins[i];
        props->mix_bins[i].mix_bin = bin;
        props->mix_bins[i].volume = std::max(-10000, voice->volume + (bin < 32 ? voice->mix_bin_volumes[bin] : 0));
    }
    props->pitch = voice->pitch;
    props->i3dl2_direct_volume = props->i3dl2_room_volume = -10000;
    return kOk;
}

HRESULT32 __stdcall VoiceSetMixBins(uint32_t self, uint32_t mix_bins) {
    GameLock lock(audio_lock());
    apply_mix_bins(*voice_of(self), mix_bins, true);
    restart_stream(*voice_of(self));
    return kOk;
}

HRESULT32 __stdcall VoiceSetMixBinVolumes(uint32_t self, uint32_t mix_bins) {
    GameLock lock(audio_lock());
    apply_mix_bins(*voice_of(self), mix_bins, false);
    return kOk;
}

HRESULT32 __stdcall VoiceSetFormat(uint32_t self, uint32_t format) {
    GameLock lock(audio_lock());
    apply_format(*voice_of(self), format);
    restart_stream(*voice_of(self));
    return kOk;
}

// DSENVELOPEDESC. Times are in units of 512 samples, the sustain level in 1/255.
struct XDsEnvelopeDesc {
    uint32_t generator;  // DSEG_MULTI 0 (pitch and filter), DSEG_AMPLITUDE 1: the XDK's SetEG reads the pitch and
                         // filter fields only for 0 (checked on TimeSplitters 2 by the xboxrecomp project)
    uint32_t mode;       // 0 disabled, 1 starts with the delay, 2 with the attack, 3 with the hold
    uint32_t delay, attack, hold, decay, release, sustain;
    int32_t pitch_scale, filter_cutoff;
};
constexpr uint32_t kEnvelopeAmplitude = 1;

// The amplitude envelope is emulated (XACT fades its sounds out with the release); the multi envelope, which
// moves pitch and filter, is not.
HRESULT32 __stdcall VoiceSetEnvelope(uint32_t self, const XDsEnvelopeDesc* desc) {
    constexpr uint32_t kUnit = 512;
    if (!desc) return kOk;
    static uint32_t logged_any[2] = {};
    if (logged_any[desc->generator & 1]++ < 40) {
        log_line("dsound: voice %p SetEG generator %u mode %u delay %u attack %u hold %u decay %u release %u sustain %u "
                 "pitch %d cutoff %d",
                 static_cast<void*>(voice_of(self)), desc->generator, desc->mode, desc->delay, desc->attack, desc->hold,
                 desc->decay, desc->release, desc->sustain, desc->pitch_scale, desc->filter_cutoff);
    }
    if (desc->generator != kEnvelopeAmplitude) return kOk;
    GameLock lock(audio_lock());
    Voice* voice = voice_of(self);
    Envelope& envelope = voice->envelope;
    envelope.enabled = desc->mode != 0;
    envelope.first_stage = desc->mode;
    envelope.delay = desc->delay * kUnit;
    envelope.attack = desc->attack * kUnit;
    envelope.hold = desc->hold * kUnit;
    envelope.decay = desc->decay * kUnit;
    envelope.release = desc->release * kUnit;
    envelope.sustain = std::min<uint32_t>(desc->sustain, 255) / 255.0f;
    static uint32_t logged = 0;
    if (logged++ < 40) {
        log_line("dsound: voice %p envelope mode %u delay %u attack %u hold %u decay %u release %u sustain %u",
                 static_cast<void*>(voice), desc->mode, desc->delay, desc->attack, desc->hold, desc->decay,
                 desc->release, desc->sustain);
    }
    return kOk;
}

// LFO, filter and headroom shape the sound on the APU; not emulated yet.
HRESULT32 __stdcall VoiceSetLfo(uint32_t self, uint32_t desc) {
    static uint32_t logged = 0;
    if (desc && logged++ < 40) {
        const uint32_t* d = guest<uint32_t>(desc);
        log_line("dsound: voice %p LFO (not emulated) %08X %08X %08X %08X %08X %08X", static_cast<void*>(voice_of(self)),
                 d[0], d[1], d[2], d[3], d[4], d[5]);
    }
    return kOk;
}
// DSFILTERDESC: mode (0 bypass, 1 DLS2 low-pass, 2 parametric EQ), Q index, then two coefficients per channel. In
// DLS2 mode they are what XAudioCalculateCutoff/Resonance give (XACT 0x410431/0x41048F): 4096 log2(2 sin(pi fc /
// 48000)) as a signed 16-bit value, and 32768 / Q. The parametric EQ is not emulated yet (the sound plays unfiltered).
struct XDsFilterDesc {
    uint32_t mode;
    uint32_t q_coefficient;
    uint32_t coefficients[4];
};

HRESULT32 __stdcall VoiceSetFilter(uint32_t self, const XDsFilterDesc* desc) {
    constexpr uint32_t kModeDls2 = 1;
    if (!desc) return kOk;
    GameLock lock(audio_lock());
    Voice* voice = voice_of(self);
    VoiceFilter& filter = voice->filter;
    const bool was_enabled = filter.enabled;
    filter.enabled = desc->mode == kModeDls2;
    for (uint32_t channel = 0; channel < 2 && filter.enabled; ++channel) {
        const auto cutoff = static_cast<int16_t>(desc->coefficients[channel * 2] & 0xFFFF);
        filter.frequency[channel] = std::min(1.0f, std::exp2(cutoff / 4096.0f));
        filter.damping[channel] = std::clamp((desc->coefficients[channel * 2 + 1] & 0xFFFF) / 32768.0f, 0.05f, 2.0f);
        if (!was_enabled) filter.low[channel] = filter.band[channel] = 0;
    }
    static uint32_t logged = 0;
    if (logged++ < 40) {
        log_line("dsound: voice %p filter mode %u q %u coefficients %04X %04X %04X %04X (cutoff %.0f Hz)",
                 static_cast<void*>(voice), desc->mode, desc->q_coefficient, desc->coefficients[0] & 0xFFFF,
                 desc->coefficients[1] & 0xFFFF, desc->coefficients[2] & 0xFFFF, desc->coefficients[3] & 0xFFFF,
                 std::asin(std::min(1.0f, std::exp2(static_cast<int16_t>(desc->coefficients[0] & 0xFFFF) / 4096.0f)) /
                           2) * 48000 / 3.14159265f);
    }
    return kOk;
}
// The one voice method Spider-Man 2 links between SetVolume and SetMixBinVolumes (0x4384BB; the stream's at 0x4385B0).
// In the library those two have SetPitch, SetLFO, SetEG, SetFilter and SetHeadroom between them, in that order
// (mc3port's table), and which one this is was a guess: SetFilter. But the game calls it once for each voice with
// {1, 2, 0, 9, 0, 0, ...}, which as a DSFILTERDESC is a low-pass at its highest cutoff with a resonance no table
// gives (32768 / 9), and as a DSENVELOPEDESC is the amplitude envelope, starting with an attack of 9 units (96 ms):
// what a game does so that its sounds do not click. Read as a filter it put a peak of some 26 dB at 8 kHz on every
// sound (the "bad sound quality" of a report of 13 November 2026, with the limiter turning the mix down for minutes).
// SM2_SETEG_AS_FILTER=1 reads it as before, to compare by ear.
HRESULT32 __stdcall VoiceSetEnvelopeNotFilter(uint32_t self, const void* desc) {
    static const bool as_filter = GetEnvironmentVariableW(L"SM2_SETEG_AS_FILTER", nullptr, 0) != 0;
    return as_filter ? VoiceSetFilter(self, static_cast<const XDsFilterDesc*>(desc))
                     : VoiceSetEnvelope(self, static_cast<const XDsEnvelopeDesc*>(desc));
}

HRESULT32 __stdcall VoiceSetHeadroom(uint32_t self, uint32_t headroom) {
    static uint32_t logged = 0;
    if (logged++ < 40) log_line("dsound: voice %p headroom %u", static_cast<void*>(voice_of(self)), headroom);
    return kOk;
}
HRESULT32 __stdcall VoiceSetOutputBuffer(uint32_t, uint32_t) { return kOk; }

// --- DirectSound 3D: where a sound is and where it is heard from (the mixer's audio_3d.h) ---
//
// The game changes everything DS3D_DEFERRED and commits it at the end of the same pass over its channels: the changes
// are taken at once, a moment early.

constexpr uint32_t kMode3dHeadRelative = 1;
constexpr uint32_t kMode3dDisable = 2;

void set_mode_3d(Voice& voice, uint32_t mode) {
    source_of(voice).head_relative = mode == kMode3dHeadRelative;
    source_of(voice).disabled = mode == kMode3dDisable;
}

HRESULT32 __stdcall VoiceSetAllParameters(uint32_t self, const XDs3dBuffer* parameters, uint32_t /*apply*/) {
    if (!parameters) return kInvalidCall;
    GameLock lock(audio_lock());
    Voice& voice = *voice_of(self);
    Source3d& source = source_of(voice);
    source.position = {parameters->position[0], parameters->position[1], parameters->position[2]};
    source.velocity = {parameters->velocity[0], parameters->velocity[1], parameters->velocity[2]};
    source.min_distance = parameters->min_distance;
    source.max_distance = parameters->max_distance;
    source.rolloff = parameters->rolloff_factor;
    source.doppler = parameters->doppler_factor;
    set_mode_3d(voice, parameters->mode);
    return kOk;
}

HRESULT32 __stdcall VoiceSetMode(uint32_t self, uint32_t mode, uint32_t /*apply*/) {
    GameLock lock(audio_lock());
    set_mode_3d(*voice_of(self), mode);
    return kOk;
}

HRESULT32 __stdcall VoiceSetRolloffCurve(uint32_t self, const float* points, uint32_t count, uint32_t /*apply*/) {
    GameLock lock(audio_lock());
    Source3d& source = source_of(*voice_of(self));
    source.curve_points = points ? std::min(count, Source3d::kMaxCurve) : 0;
    std::copy_n(points, source.curve_points, source.curve.begin());
    return kOk;
}

HRESULT32 __stdcall DsSetDistanceFactor(uint32_t, float, uint32_t) { return kOk; }  // the game's is 1

HRESULT32 __stdcall DsSetOrientation(uint32_t, float front_x, float front_y, float front_z, float top_x, float top_y,
                                     float top_z, uint32_t /*apply*/) {
    GameLock lock(audio_lock());
    audio_listener().front = {front_x, front_y, front_z};
    audio_listener().top = {top_x, top_y, top_z};
    return kOk;
}

HRESULT32 __stdcall DsSetPosition(uint32_t, float x, float y, float z, uint32_t /*apply*/) {
    GameLock lock(audio_lock());
    audio_listener().position = {x, y, z};
    return kOk;
}

HRESULT32 __stdcall DsSetVelocity(uint32_t, float x, float y, float z, uint32_t /*apply*/) {
    GameLock lock(audio_lock());
    audio_listener().velocity = {x, y, z};
    return kOk;
}

// --- buffers ---

HRESULT32 __stdcall BufferPlay(uint32_t self, uint32_t, uint32_t, uint32_t flags) {
    GameLock lock(audio_lock());
    Voice* voice = voice_of(self);
    trace_voice(*voice, "play", flags);
    if (flags & kPlayFromStart) voice->position = 0;
    if (!voice->playing) voice->active_chunks = 0;
    if (!voice->playing || voice->envelope_stage == EnvelopeStage::kRelease) start_envelope(*voice);
    voice->looping = (flags & kPlayLooping) != 0;
    voice->playing = true;
    voice->paused = false;
    return kOk;
}

// 1 PAUSE, 2 SYNCHPLAYBACK, with which the game resumes (see StreamPause). The game pauses its buffers when its pause
// menu opens.
HRESULT32 __stdcall BufferPause(uint32_t self, uint32_t pause) {
    GameLock lock(audio_lock());
    Voice* voice = voice_of(self);
    trace_voice(*voice, "pause", pause);
    voice->paused = pause == 1 || pause == 3;
    return kOk;
}

void stop_buffer(Voice& voice) {
    voice.playing = false;
    voice.paused = false;
    voice.envelope_stage = EnvelopeStage::kOff;
}

HRESULT32 __stdcall BufferStop(uint32_t self) {
    GameLock lock(audio_lock());
    Voice* voice = voice_of(self);
    trace_voice(*voice, "stop", 0);
    stop_buffer(*voice);
    return kOk;
}

// DSBSTOPEX_ENVELOPE fades out with the envelope's release, DSBSTOPEX_RELEASEWAVEFORM leaves the loop and plays on
// to the end; with both (what XACT uses) the voice ends with whichever comes first. A voice whose envelope is off
// (SetEG mode 0) has no release to play: it just leaves the loop and plays to the end. A paused voice is silent and
// would never get to its end: it stops at once. The game frees a channel it has stopped only once its buffer is neither
// playing nor paused (0x38C642 in the World build).
HRESULT32 __stdcall BufferStopEx(uint32_t self, uint32_t, uint32_t, uint32_t flags) {
    GameLock lock(audio_lock());
    Voice* voice = voice_of(self);
    trace_voice(*voice, "stopex", flags);
    if (voice->paused) {
        stop_buffer(*voice);
        return kOk;
    }
    if (flags & kStopExReleaseWaveform) voice->looping = false;
    if ((flags & kStopExEnvelope) && voice->envelope.enabled) {
        if (voice->playing) release_voice(*voice);
    } else if (!(flags & kStopExReleaseWaveform)) {
        stop_buffer(*voice);
    }
    return kOk;
}

HRESULT32 __stdcall BufferSetPlayRegion(uint32_t self, uint32_t start, uint32_t length) {
    GameLock lock(audio_lock());
    Voice* voice = voice_of(self);
    voice->play_start = start;
    voice->play_length = length;
    voice->loop_start = 0;
    voice->loop_length = 0;
    return kOk;
}

HRESULT32 __stdcall BufferSetLoopRegion(uint32_t self, uint32_t start, uint32_t length) {
    GameLock lock(audio_lock());
    Voice* voice = voice_of(self);
    voice->loop_start = start;
    voice->loop_length = length;
    return kOk;
}

HRESULT32 __stdcall BufferGetStatus(uint32_t self, uint32_t* status) {
    GameLock lock(audio_lock());
    const Voice* voice = voice_of(self);
    *status = (voice->playing ? kStatusPlaying : 0) | (voice->playing && voice->looping ? kStatusLooping : 0) |
              (voice->paused ? kStatusPaused : 0);
    return kOk;
}

// The write cursor runs one APU frame (32 samples) ahead of the play cursor, like the hardware. A bigger lead
// (it was 10 ms) traps Bink: it fills silence until write - play is small and never re-reads the cursors.
uint32_t write_cursor_of(const Voice& voice, uint32_t play) {
    constexpr uint32_t kApuFrameSamples = 32;
    const uint32_t ahead = frames_to_bytes(voice, kApuFrameSamples);
    return voice.size ? (play + ahead) % voice.size : play;
}

HRESULT32 __stdcall BufferGetCurrentPosition(uint32_t self, uint32_t* play_cursor, uint32_t* write_cursor) {
    GameLock lock(audio_lock());
    const Voice* voice = voice_of(self);
    const uint32_t play = buffer_play_cursor(*voice);
    if (play_cursor) *play_cursor = play;
    if (write_cursor) *write_cursor = write_cursor_of(*voice, play);
    return kOk;
}

HRESULT32 __stdcall BufferSetCurrentPosition(uint32_t self, uint32_t offset) {
    GameLock lock(audio_lock());
    Voice* voice = voice_of(self);
    voice->position = offset > voice->play_start ? bytes_to_frames(*voice, offset - voice->play_start) : 0;
    return kOk;
}

HRESULT32 __stdcall BufferLock(uint32_t self, uint32_t offset, uint32_t bytes, uint32_t* pointer1, uint32_t* bytes1,
                               uint32_t* pointer2, uint32_t* bytes2, uint32_t flags) {
    GameLock lock(audio_lock());
    Voice* voice = voice_of(self);
    if (!voice->data || voice->size == 0) return kInvalidCall;
    if (flags & kLockEntireBuffer) bytes = voice->size;
    if (flags & kLockFromWriteCursor) offset = write_cursor_of(*voice, buffer_play_cursor(*voice));
    offset %= voice->size;
    bytes = std::min(bytes, voice->size);
    const uint32_t first = std::min(bytes, voice->size - offset);
    *pointer1 = address_of(voice->data + offset);
    *bytes1 = first;
    if (pointer2) *pointer2 = first < bytes ? address_of(voice->data) : 0;
    if (bytes2) *bytes2 = bytes - first;
    static uint32_t logged = 0;
    if (logged++ < 40) {
        log_line("dsound: lock voice %p offset %u bytes %u flags %X (play %u, size %u)", static_cast<void*>(voice),
                 offset, bytes, flags, buffer_play_cursor(*voice), voice->size);
    }
    return kOk;
}

HRESULT32 __stdcall BufferUnlock(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t) { return kOk; }

HRESULT32 __stdcall BufferSetBufferData(uint32_t self, uint32_t data, uint32_t bytes) {
    GameLock lock(audio_lock());
    Voice* voice = voice_of(self);
    static uint32_t logged = 0;
    if (logged++ < 30) {
        log_line("dsound: set buffer data %p: data %08X bytes %u (format tag %X, %u ch, %u Hz)",
                 static_cast<void*>(voice), data, bytes, voice->format.format_tag, voice->format.channels,
                 voice->format.samples_per_second);
    }
    // SM2_DUMP_BUFFER=<bytes>: the raw data of buffers of that size go to buffer-<size>-<address>.bin, once each.
    static const uint32_t dump_size = [] {
        char value[16] = {};
        return GetEnvironmentVariableA("SM2_DUMP_BUFFER", value, sizeof(value)) ? std::strtoul(value, nullptr, 10) : 0ul;
    }();
    static std::vector<uint32_t> dumped;
    if (data && bytes == dump_size && std::find(dumped.begin(), dumped.end(), data) == dumped.end()) {
        dumped.push_back(data);
        char name[64];
        std::snprintf(name, sizeof(name), "buffer-%u-%08X.bin", bytes, data);
        if (FILE* file = std::fopen(name, "wb")) {
            std::fwrite(guest<uint8_t>(data), 1, bytes, file);
            std::fclose(file);
        }
    }
    voice->owned_data.clear();
    voice->data = data ? guest<uint8_t>(data) : nullptr;
    voice->size = data ? bytes : 0;
    voice->play_start = voice->play_length = voice->loop_start = voice->loop_length = 0;
    voice->position = 0;
    voice->decoded_block = -1;
    return kOk;
}

// --- streams: exported functions ---

// 0 RESUME, 1 PAUSE, 2 SYNCHPLAYBACK, 3 PAUSENOACTIVATE (a pause; Midnight Club 3 uses it, Spider-Man 2 does not).
// The game resumes with 2, held only until the SynchPlayback at the end of the same pass over its channels (0x38CAF2 in
// the World build): taken as a resume at once. Taken as a pause, a stream paused once (the music under the opening
// film) stayed silent for good.
HRESULT32 __stdcall StreamPause(uint32_t self, uint32_t pause) {
    GameLock lock(audio_lock());
    voice_of(self)->paused = pause == 1 || pause == 3;
    restart_stream(*voice_of(self));
    return kOk;
}

// An asynchronous flush (XACT stops its streams with ASYNC, plus ENVELOPE to fade them) happens later in the mixer,
// after the release; from then on the stream keeps packets unplayed (see Voice::stopped_by_flush).
HRESULT32 __stdcall StreamFlushEx(uint32_t self, uint32_t, uint32_t, uint32_t flags) {
    if (!(flags & (kFlushExAsync | kFlushExEnvelope))) return StreamFlush(self);
    GameLock lock(audio_lock());
    release_voice(*voice_of(self));
    return kOk;
}

// DirectSoundUseLightHRTF: the 3D calculation the game chooses, the one audio_3d.h follows.
void __stdcall DirectSoundUseLightHRTF() {}

// IDirectSound::SynchPlayback(pds): starts what was held for it (StreamPause and BufferPause hold nothing). The game
// calls it at every pass over its channels.
void __stdcall DsSynchPlayback(uint32_t) { DirectSoundDoWork(); }

// DirectSoundCreateBuffer(desc, buffer): the global way to make a buffer.
HRESULT32 __stdcall DirectSoundCreateBuffer(const XDsBufferDesc* desc, uint32_t* buffer) {
    return DsCreateSoundBuffer(0, desc, buffer, 0);
}

struct Redirect {
    uint32_t address;  // Italy; build_address moves it to the other builds
    const void* function;
    const char* name;
};

#define R(address, function) {address, reinterpret_cast<const void*>(&function), #function}

const Redirect kRedirects[] = {
    // Global functions.
    R(0x43A0D2, DirectSoundCreate),
    R(0x43A119, DirectSoundCreateBuffer),
    R(0x43A170, DirectSoundCreateStream),
    R(0x4385D7, DirectSoundDoWork),
    // IDirectSound.
    R(0x4373CA, DirectSoundRelease),
    R(0x438444, DsDownloadEffectsImage),
    R(0x439B22, DsCommitDeferredSettings),
    R(0x43846B, DsEnableHeadphones),
    // IDirectSoundBuffer.
    R(0x43849F, VoiceSetVolume),
    R(0x4384F3, BufferPlay),
    R(0x438517, BufferStop),
    R(0x43852F, BufferStopEx),
    R(0x438553, BufferPause),
    R(0x43856F, BufferSetLoopRegion),
    R(0x43858F, BufferGetStatus),
    R(0x4384BB, VoiceSetEnvelopeNotFilter),
    R(0x4384D7, VoiceSetMixBinVolumes),
    R(0x438F16, VoiceSetFrequency),
    R(0x438F32, VoiceSetMixBins),
    R(0x438FB2, BufferSetPlayRegion),
    R(0x43960A, VoiceSetFormat),
    R(0x439626, BufferSetBufferData),
    // IDirectSoundStream (the XMediaObject methods go through the stream's vtable).
    R(0x4385AB, VoiceSetVolume),
    R(0x4385B0, VoiceSetEnvelopeNotFilter),
    R(0x4385B5, VoiceSetMixBinVolumes),
    R(0x4385BA, StreamPause),
    R(0x4385BF, StreamFlushEx),
    R(0x438FD2, VoiceSetFrequency),
    R(0x438FD7, VoiceSetMixBins),
    R(0x439646, VoiceSetFormat),
    // DirectSound 3D.
    R(0x4373F6, DirectSoundUseLightHRTF),
    R(0x438F4E, VoiceSetAllParameters),
    R(0x438F6E, VoiceSetMode),
    R(0x438F8E, VoiceSetRolloffCurve),
    R(0x438FDC, VoiceSetAllParameters),
    R(0x438FE1, VoiceSetMode),
    R(0x438FE6, VoiceSetRolloffCurve),
    R(0x439E54, DsSetDistanceFactor),
    R(0x439E78, DsSetOrientation),
    R(0x439EC2, DsSetPosition),
    R(0x439EF7, DsSetVelocity),
    R(0x438487, DsSynchPlayback),
};

#undef R

}  // namespace

void install_dsound_hle(const Xbe& xbe) {
    constexpr uint32_t kTitleId = 0x4156002B;
    const bool dsound_5849 = std::any_of(xbe.libraries().begin(), xbe.libraries().end(), [](const XbeLibrary& library) {
        return library.name == "DSOUND" && library.build == 5849;
    });
    if (xbe.title_id() != kTitleId || !dsound_5849 || !build_address(xbe, kRedirects[0].address)) {
        log_line("dsound: not the XBE these addresses were taken from; DirectSound is not replaced");
        return;
    }
    for (const Redirect& redirect : kRedirects) {
        const uint32_t address = build_address(xbe, redirect.address);
        auto* code = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(address));
        code[0] = 0xE9;  // jmp rel32
        const uint32_t relative = address_of(redirect.function) - (address + 5);
        std::memcpy(code + 1, &relative, sizeof(relative));
    }
    log_line("dsound: %u DirectSound entry points redirected to the XAudio2 mixer",
             static_cast<uint32_t>(sizeof(kRedirects) / sizeof(kRedirects[0])));
}

}  // namespace xport::pc
