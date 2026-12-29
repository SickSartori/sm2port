#pragma once

// The mixer's look-ahead limiter. Header-only, without the device, so that tests can check it.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>

#include "pc/audio_mixer.h"

namespace xport::pc {

// Look-ahead limiter. The mix of many voices often goes past full scale while driving; clipping each sample (even
// softly) bends the waveform and sounds harsh. Instead the output is delayed by kLookAhead frames, and the gain
// comes down smoothly over that time to just what the coming peak needs, then recovers over `release_seconds`: only
// the level moves, the waveform stays intact. One per bus, on the output thread only.
class Limiter {
public:
    Limiter(float ceiling, float release_seconds)
        : ceiling_(ceiling), release_(1.0f - std::exp(-1.0f / (release_seconds * kOutputRate))) {
        std::fill(std::begin(required_), std::end(required_), 1.0f);
        std::fill(std::begin(window_), std::end(window_), 1.0f);
    }

    // Returns how many frames were turned down.
    uint32_t process(float* samples, uint32_t frames) {
        uint32_t limited = 0;
        for (uint32_t n = 0; n < frames; ++n) {
            float* frame = samples + n * 2;
            // The gain this frame needs to stay under the ceiling, and the lowest one over the last kWindow frames
            // (this one back to the one about to go out).
            const float magnitude = std::max(std::abs(frame[0]), std::abs(frame[1]));
            required_[cursor_] = magnitude > ceiling_ ? ceiling_ / magnitude : 1.0f;
            float lowest = 1.0f;
            for (const float gain : required_) lowest = std::min(lowest, gain);
            // A moving average of those minimums: each of them covers the outgoing frame, so the average never asks
            // for more than that frame allows, and it has no steps.
            sum_ += lowest - window_[cursor_];
            window_[cursor_] = lowest;
            cursor_ = (cursor_ + 1) % kWindow;
            const float attack = static_cast<float>(sum_ / kWindow);
            gain_ = attack < gain_ ? attack : std::min(attack, gain_ + (1.0f - gain_) * release_);
            // Out goes the frame from kLookAhead frames ago.
            float* delayed = delay_[delay_cursor_];
            const float left = delayed[0], right = delayed[1];
            delayed[0] = frame[0];
            delayed[1] = frame[1];
            delay_cursor_ = (delay_cursor_ + 1) % kLookAhead;
            frame[0] = std::clamp(left * gain_, -1.0f, 1.0f);
            frame[1] = std::clamp(right * gain_, -1.0f, 1.0f);
            if (gain_ < 0.99f) ++limited;
        }
        return limited;
    }

    // The gain now in force (1: nothing is turned down).
    float gain() const { return gain_; }

    static constexpr uint32_t kLookAhead = kOutputRate / 500;  // 2 ms

private:
    static constexpr uint32_t kWindow = kLookAhead + 1;
    const float ceiling_, release_;
    float required_[kWindow], window_[kWindow], delay_[kLookAhead][2] = {};
    double sum_ = kWindow;  // double: a running sum in float would drift over hours
    float gain_ = 1;
    uint32_t cursor_ = 0, delay_cursor_ = 0;
};

// The mixer's two buses and their limiters. Many effect voices at once add up to several times full scale: one limiter
// on the whole mix took the music down with them (in mc3port's scripted race by 14 dB) and brought it back over 150 ms,
// which sounds like the music jumping and the volume pumping. So the effects have a limiter of their own, and the music
// (the songs, the voices' lines, the films' sound: every stream) is not touched by it. The limiter on the sum of both is
// then asked for little: it only catches the moments when a loud effect and a loud music peak fall together. The same
// code and values in mc3port and sm2port (is_effects_voice below tells the buses apart).
class LimitedBuses {
public:
    static constexpr float kEffectsCeiling = 0.6f;
    static constexpr float kMixCeiling = 0.9f;
    static constexpr float kRelease = 0.15f;  // seconds

    struct Turned {
        uint32_t effects = 0;  // frames the effects' limiter turned down
        uint32_t mix = 0;      // frames the last limiter turned down: the music went down with them
    };

    // Adds `effects` to `music`, both of `frames` stereo frames, and leaves the sum in `music`. `effects` is left limited.
    // `volume` comes after the limiters: before them, a low one kept loud effects under their ceiling, and they covered the music.
    Turned combine(float* music, float* effects, uint32_t frames, float volume = 1) {
        Turned turned;
        turned.effects = effects_.process(effects, frames);
        for (uint32_t i = 0; i < frames * 2; ++i) music[i] += effects[i];
        turned.mix = mix_.process(music, frames);
        for (uint32_t i = 0; i < frames * 2; ++i) music[i] *= volume;
        return turned;
    }

    // The gains now in force (1: nothing is turned down).
    float effects_gain() const { return effects_.gain(); }
    float mix_gain() const { return mix_.gain(); }

private:
    Limiter effects_{kEffectsCeiling, kRelease};
    Limiter mix_{kMixCeiling, kRelease};
};

// Whether a voice is one of the game's effects, which the effects' limiter looks after. Spider-Man 2 plays its effects
// as buffers: one-shot samples (none loops, the longest plays for 2 seconds) cut from one big sound bank, ADPCM at 12 to 24 kHz,
// with flags 0x10 for the positioned ones and 0 for the rest (listed with SM2_AUDIO_TRACE). Everything it streams stays
// with the music: the songs, the films' sound (the stream that starts with each film's first frame) and the other
// streams, flags 0 in every run, among which most likely the voices' lines. A buffer of a kind none of the runs showed
// would be taken for an effect.
inline bool is_effects_voice(const Voice& voice) { return !voice.is_stream; }

}  // namespace xport::pc
