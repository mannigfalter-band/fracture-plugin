// SPDX-FileCopyrightText: 2026 FRACTURE contributors
// SPDX-License-Identifier: MIT
// See LICENSES/MIT.txt for the copyright and permission notice.

#pragma once
#include <algorithm>
#include <cmath>

namespace fr {
inline float mix(float a, float b, float t) noexcept {
    return a + t * (b - a);
}
inline float unit(float x) noexcept {
    return std::clamp(x, 0.f, 1.f);
}
inline float lp(float &z, float x, float k) noexcept {
    return z += k * (x - z);
}
struct Texture {
    float env = 0, guide = 0, prev = 0, last = 0, coin = 1, dc = 0, crossover = 0;
    float tick(float x, float random, float dt, float shape) noexcept {
        // A polarity guide with short memory avoids hard corners at the carrier zeros.
        float lag = lp(guide, x, dt / (dt + .00022f));
        float a = std::abs(x);
        lp(env, a, dt / (dt + (a > env ? .0015f : .034f)));
        if ((x < 0) != (last < 0))
            coin = random < 0 ? -1.f : 1.f;
        last = x;
        float sign = std::clamp((.36f * x + .64f * lag) * 3.2f / (env + 1.e-9f), -1.f, 1.f);
        return x * mix(sign, coin, shape);
    }
    float run(float x, float random, float dt, float depth, float shape, float cutoff, float freq) noexcept {
        // Two evaluations per sample, triangular decimation on the nonlinear branch.
        float midpoint = tick((prev + x) * .5f, random, dt * .5f, shape);
        prev = x;
        float end = tick(x, random, dt * .5f, shape);
        float folded = (previousFold + 2 * midpoint + end) * .25f;
        previousFold = end;
        folded -= lp(dc, folded, dt / (dt + .008f));
        float delta = depth * (folded * 1.52f - x);
        float low = lp(crossover, delta, cutoff);
        float band = freq < .5f ? low : delta - low;
        float distance = std::abs(2 * freq - 1);
        return x + mix(delta, band, unit(distance * 10)) * unit((1 - distance) * 12);
    }
    float previousFold = 0;
};
} // namespace fr
