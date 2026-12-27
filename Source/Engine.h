// SPDX-FileCopyrightText: 2026 FRACTURE contributors
// SPDX-License-Identifier: MIT
// See LICENSES/MIT.txt for the copyright and permission notice.

#pragma once
#include "Texture.h"
#include <array>
#include <cstdint>
namespace fr {
enum Index {
    Algo,
    Depth,
    Freq,
    Shape,
    Tone,
    Mix,
    Spread,
    Drift,
    Input,
    Output,
    Bass,
    Transient,
    Decay,
    Attack,
    Release,
    Harmonic,
    Rate,
    Correlation,
    Match,
    Protect,
    Bypass,
    Momentary,
    Gate,
    Count
};
struct Spec {
    const char *id;
    const char *name;
    float lo = 0, hi = 100, step = .1f;
    const char *unit = "%";
};
inline constexpr Spec specs[Count] = {{"algo", "ALGORITHM", 0, 3, 1, ""},
                                      {"depth", "DEPTH"},
                                      {"freq", "FREQ"},
                                      {"shape", "SHAPE"},
                                      {"tone", "TONE"},
                                      {"mix", "MIX"},
                                      {"spread", "SPREAD"},
                                      {"drift", "INSTABILITY"},
                                      {"input", "Input", -24, 18, .1f, "dB"},
                                      {"output", "Output", -36, 16, .1f, "dB"},
                                      {"bass", "Bass Protect", 0, 500, 1, "Hz"},
                                      {"transient", "Transient Protect"},
                                      {"decay", "Decay"},
                                      {"attack", "Attack", 5, 3000, 1, "ms"},
                                      {"release", "Release", 10, 4000, 1, "ms"},
                                      {"harmonic", "Harmonic Sense"},
                                      {"rate", "Drift Rate", .02f, 4, .01f, "Hz"},
                                      {"corr", "Correlation"},
                                      {"match", "Level Match", 0, 1, 1, ""},
                                      {"protect", "Peak Protect", 0, 1, 1, ""},
                                      {"bypass", "Bypass", 0, 1, 1, ""},
                                      {"momentary", "Momentary", 0, 1, 1, ""},
                                      {"gate", "Hold", 0, 1, 1, ""}};
using Params = std::array<float, Count>;
inline constexpr int programCount = 12;
inline constexpr const char *names[] = {
    "Broken Ivory", "Dust on Felt",  "Porcelain", "Wounded Piano", "Rusted Strings",  "Fractured Glass",
    "Hollow Steel", "Electric Moth", "Monolith",  "Entropy",       "Beautiful Decay", "Disintegration"};
inline constexpr const char *algorithms[] = {"Wave Sampler", "Texture", "Noise FM", "Phase Distortion"};
inline constexpr Params programs[] = {
    // alg depth freq shape tone mix spread drift | in out bass trans decay attack release harmonic rate
    // correlation match peak
    {1, 41, 59, 12, 53, 43, 16, 10, 0, 0, 165, 86, 74, 540, 1100, 36, .19f, 81, 1, 1},
    {1, 27, 42, 29, 30, 46, 12, 19, 0, 0, 96, 72, 48, 310, 820, 18, .27f, 85, 1, 1},
    {0, 64, 69, 12, 59, 34, 11, 7, 0, 0, 220, 72, 58, 360, 760, 28, .12f, 85, 1, 1},
    {1, 86, 55, 33, 57, 65, 21, 17, 0, -1, 155, 68, 56, 480, 1000, 95, .32f, 66, 1, 1},
    {1, 48, 52, 22, 47, 54, 9, 12, 0, 0, 100, 47, 14, 145, 530, 23, .39f, 84, 1, 1},
    {0, 79, 51, 59, 57, 52, 24, 16, 0, -1, 135, 56, 23, 180, 560, 40, .35f, 65, 1, 1},
    {2, 76, 78, 97, 61, 55, 14, 9, 0, -1, 143, 30, 22, 160, 590, 11, .16f, 79, 1, 1},
    {2, 49, 12, 68, 54, 64, 52, 62, 0, 0, 85, 34, 28, 110, 530, 0, 1.48f, 34, 1, 1},
    {3, 87, 53, 43, 25, 78, 19, 14, 0, -2, 67, 16, 0, 240, 900, 20, .13f, 72, 1, 1},
    {0, 55, 31, 77, 43, 86, 46, 55, 0, -1, 109, 66, 95, 1560, 2300, 15, .09f, 52, 1, 1},
    {3, 60, 44, 21, 36, 55, 29, 27, 0, 0, 152, 69, 60, 620, 1800, 28, .15f, 68, 1, 1},
    {3, 100, 69, 93, 65, 96, 58, 75, 0, -3, 44, 8, 4, 50, 390, 5, .87f, 28, 1, 1}};
struct Random {
    uint32_t s;
    float next() noexcept {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return (s >> 8) / 8388608.f - 1;
    }
};
struct Sampler {
    float phase = 0, held = 0, prev = 0, sum = 0, total = 0, average = 0;
    float run(float, float, float, float, float) noexcept;
};
struct Filter {
    float b = 0, l = 0;
    float run(float x, float g, float damping) noexcept;
};
struct Channel {
    Texture texture;
    Sampler wave;
    Filter fm, pd;
    std::array<float, 2048> ring{};
    float history(int i) const noexcept { return ring[unsigned(i) & 2047]; }
    float read(int i, float offset) const noexcept;
    float bright = 0, bass = 0, slope = 0, drift = 0, destination = 0;
    float xx = 0, xy = 0, yy = 0;
    float complexity(int i, int lag, float k) noexcept;
};
class Engine {
  public:
    void prepare(double fs, const Params &) noexcept;
    void process(float *left, float *right, int frames, const Params &) noexcept;
    int latency() const noexcept { return delay; }
    float activity = 0;

  private:
    Channel c[2];
    Random common{0x8173ac71}, independent{0xc139415d}, motion{0x2ad71935};
    Params p{};
    float weights[4]{};
    int pos = 0, delay = 96, lag = 20;
    bool initial = true;
    float dt = 1.f / 48000, slow = 0, fast = 0, peak = 0, tail = 0, hit = 0, phase = 1;
    float reference = 0, result = 0, compensation = 1;
    struct Control {
        float tick = 0, g = 0, cross = 0, excite = 0, amp = 0, ampGoal = 0;
    } ctrl[2];
    float inGoal = 1, outGoal = 1, gainIn = 1, gainOut = 1, hp = 0, attack = 0, release = 0;
};
} // namespace fr
