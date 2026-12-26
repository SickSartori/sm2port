#pragma once

// DirectSound 3D for the mixer's stereo output: how loud a positioned sound is in each ear.
//
// Distance and angle are computed as the DirectSound library linked into the game does with DirectSoundUseLightHRTF
// (World build: 0x43AB66 the distance, 0x43ADBA the angle, 0x43AD07 the Doppler shift): on the ground plane only, the
// height left out. The Xbox then filters each ear's sound; here the angle becomes a level per ear, with values of ours.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace xport::pc {

struct Vector3 {
    float x = 0, y = 0, z = 0;
};

struct Listener3d {
    Vector3 position, velocity;
    Vector3 front{0, 0, 1}, top{0, 1, 0};
};

struct Source3d {
    static constexpr uint32_t kMaxCurve = 16;

    bool head_relative = false;  // the position is relative to the listener
    bool disabled = false;       // DS3DMODE_DISABLE: heard as if at the listener
    Vector3 position, velocity;
    float min_distance = 1, max_distance = 1e9f;
    float rolloff = 1, doppler = 1;
    // SetRolloffCurve: levels at equal steps from the minimum distance (1, not in the table) to the maximum one.
    std::array<float, kMaxCurve> curve{};
    uint32_t curve_points = 0;
};

// The level at `distance`: whole up to the minimum distance, then along the curve; without one, DirectSound's
// 1 / (1 + rolloff (distance / minimum - 1)). Beyond the maximum distance it stays as at the maximum.
inline float distance_gain(const Source3d& source, float distance) {
    if (!(distance > source.min_distance)) return 1;
    distance = std::min(distance, std::max(source.max_distance, source.min_distance));
    if (source.curve_points == 0) {
        const float ratio = distance / std::max(source.min_distance, 1e-3f) - 1;
        return 1 / (1 + std::max(source.rolloff, 0.0f) * ratio);
    }
    const float span = source.max_distance - source.min_distance;
    if (!(span > 0)) return source.curve[source.curve_points - 1];
    const float along = (distance - source.min_distance) / span * static_cast<float>(source.curve_points);
    const uint32_t step = std::min(static_cast<uint32_t>(along), source.curve_points - 1);
    const float from = step == 0 ? 1.0f : source.curve[step - 1];
    return from + (source.curve[step] - from) * (along - static_cast<float>(step));
}

struct Heard3d {
    float left = 1, right = 1;
    int32_t pitch = 0;  // Doppler shift, 4096 per octave
};

inline Heard3d hear(const Source3d& source, const Listener3d& listener) {
    constexpr float kFront = 1.2f;    // straight ahead each ear gets 0.85
    constexpr float kWidth = 0.7f;    // a sound at one side is still heard in the other ear, 12 dB lower
    constexpr float kBehind = 0.75f;  // behind a little lower: the only thing that tells it from ahead in two ears
    constexpr float kBeside = 1.0f;   // nearer than this the side fades out: a sound on the listener has none
    constexpr float kQuarterTurn = 1.5707963f;
    constexpr float kSoundSpeed = 342.0f;

    Heard3d heard;
    const float centre = kFront * std::sqrt(0.5f);
    heard.left = heard.right = centre;
    if (source.disabled) return heard;
    float x = source.position.x, z = source.position.z;
    if (!source.head_relative) x -= listener.position.x, z -= listener.position.z;
    const float distance = std::sqrt(x * x + z * z);
    const float gain = distance_gain(source, distance);
    heard.left = heard.right = centre * gain;
    if (!(distance > 1e-3f)) return heard;
    x /= distance, z /= distance;

    const Vector3 front = source.head_relative ? Vector3{0, 0, 1} : listener.front;
    const Vector3 top = source.head_relative ? Vector3{0, 1, 0} : listener.top;
    const float ahead = front.x * x + front.z * z;
    const float right = (top.y * front.z - top.z * front.y) * x + (top.x * front.y - top.y * front.x) * z;
    const float length = std::sqrt(ahead * ahead + right * right);
    if (length > 1e-3f) {
        const float near_fade = std::min(distance / kBeside, 1.0f);
        const float side = right / length * near_fade;
        const float behind = std::max(-ahead / length, 0.0f) * near_fade;
        const float angle = kQuarterTurn / 2 * (1 + kWidth * side);
        const float level = kFront * gain * (1 - (1 - kBehind) * behind);
        heard.left = level * std::cos(angle);
        heard.right = level * std::sin(angle);
    }

    float away = source.velocity.x * x + source.velocity.z * z;
    if (!source.head_relative) away -= listener.velocity.x * x + listener.velocity.z * z;
    away *= source.doppler;
    if (away != 0) {
        const float factor = std::clamp(1 - away / kSoundSpeed, 1 / 256.0f, 2.0f);
        heard.pitch = static_cast<int32_t>(std::lround(4096 * std::log2(factor)));
    }
    return heard;
}

struct Voice;

// Where the voice's sound is (audio_mixer.cpp keeps it beside xport's Voice) and where the player hears from. Both under
// audio_lock().
Source3d& source_of(Voice& voice);
Listener3d& audio_listener();

}  // namespace xport::pc
