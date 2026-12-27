// SPDX-FileCopyrightText: 2026 FRACTURE contributors
// SPDX-License-Identifier: MIT
// See LICENSES/MIT.txt for the copyright and permission notice.

#include "Engine.h"
namespace fr {
namespace {
constexpr float pi = 3.14159265f;
float safe(float x) noexcept {
    return std::isfinite(x) ? std::clamp(x, -16.f, 16.f) : 0.f;
}
float pole(float f, float dt) noexcept {
    return 1 - std::exp(-2 * pi * f * dt);
}
float limit(float x) noexcept {
    float over = std::max(0.f, std::abs(x) - .84f);
    return over == 0 ? x : std::copysign(.84f + .14f * over / (.14f + over), x);
}
void glide(float &a, float b, float k) noexcept {
    float old = a;
    lp(a, b, k);
    if (old == a || std::abs(a - b) < 1.e-7f)
        a = b;
}
Params sanitize(Params a) noexcept {
    for (int i = 0; i < Count; ++i)
        a[i] = std::isfinite(a[i]) ? std::clamp(a[i], specs[i].lo, specs[i].hi) : programs[0][i];
    a[Algo] = std::round(a[Algo]);
    return a;
}
} // namespace
float Sampler::run(float x, float step, float u, float d, float s) noexcept {
    float w = .002f + (u + 1) * (u + 1);
    sum += x * w;
    total += w;
    phase += step;
    if (phase >= 1) {
        phase -= 1;
        prev = held;
        held = x;
        average = sum / total;
        total = sum = 0;
    }
    float linear = mix(prev, held, phase);
    float sample = s < .5f ? mix(linear, average, 2 * s) : mix(average, held, 2 * s - 1);
    return d < .5f ? mix(x, sample, 2 * d) : sample - (2 * d - 1) * x;
}
// Trapezoidal state variable filter. l is the integral of the band signal.
float Filter::run(float x, float g, float damping) noexcept {
    float band = (b + g * (x - l)) / (1 + g * (g + damping));
    float low = l + g * band;
    b = 2 * band - b;
    l = 2 * low - l;
    return band;
}
float Channel::read(int i, float offset) const noexcept {
    int n = int(std::floor(offset));
    float t = offset - n;
    float a = history(i + n - 1), b = history(i + n), c = history(i + n + 1), d = history(i + n + 2);
    return b + .5f * t * (c - a + t * (2 * a - 5 * b + 4 * c - d + t * (3 * (b - c) + d - a)));
}
float Channel::complexity(int i, int h, float k) noexcept {
    // A sinusoid obeys x[n]+x[n-2h]=2*cos(w*h)*x[n-h].
    float x = history(i - h), y = history(i) + history(i - 2 * h);
    lp(xx, x * x, k);
    lp(xy, x * y, k);
    lp(yy, y * y, k);
    return unit(2.4f * std::sqrt(std::max(0.f, yy - xy * xy / (xx + 1.e-14f)) / (xx + 1.e-11f)));
}
void Engine::prepare(double fs, const Params &start) noexcept {
    *this = Engine{};
    dt = 1.f / float(std::clamp(fs, 8000., 384000.));
    delay = int(std::round(.002f / dt));
    lag = int(std::round(.00045f / dt));
    p = sanitize(start);
    weights[int(p[Algo])] = 1;
}
void Engine::process(float *left, float *right, int frames, const Params &params) noexcept {
    const Params target = sanitize(params);
    const int channels = right ? 2 : 1;
    const float slew = dt / (.008f + dt), fade = dt / (.006f + dt);
    float *data[] = {left, right};
    for (int n = 0; n < frames; ++n) {
        for (int j = 1; j < Count; ++j)
            glide(p[j], target[j], slew);
        for (int j = 0; j < 4; ++j)
            glide(weights[j], j == int(target[Algo]) ? 1.f : 0.f, fade);
        float d = p[Depth] * .01f, s = p[Shape] * .01f, width = p[Spread] * .01f;
        float decorrelate = width * (1 - .01f * p[Correlation]);
        phase += dt * p[Rate];
        if (phase >= 1) {
            phase -= 1;
            c[0].destination = motion.next();
            c[1].destination = motion.next();
        }
        for (auto &ch : c)
            lp(ch.drift, ch.destination, dt * p[Rate] * 3);
        if ((pos & 15) == 0) {
            inGoal = std::exp2(p[Input] / 6.0206f);
            outGoal = std::exp2(p[Output] / 6.0206f);
            hp = pole(std::max(15.f, p[Bass]), dt);
            attack = dt * 1000 / p[Attack];
            release = dt * 1000 / p[Release];
            for (int j = 0; j < channels; ++j) {
                auto &q = ctrl[j];
                float move = mix(c[0].drift, c[j].drift, decorrelate);
                float f = unit(.01f * p[Freq] + move * .0016f * p[Drift] + (j ? .009f : -.009f) * width);
                q.tick = std::min(.99f, dt * 40 * std::exp2(f * 9.103288f));
                float hz = std::min(.42f / dt, 6 * std::exp2(f * 9.965784f));
                q.g = std::tan(pi * hz * dt);
                q.cross = pole(20 * std::exp2((f < .5f ? 2 * f : 2 * f - 1) * 10), dt);
                q.excite = std::sqrt(std::max(0.f, 1 - s) * 1.8f / q.g);
                q.ampGoal = .85f * delay * d * d / (1 + hz * .00085f);
            }
        }
        if (initial) {
            gainIn = inGoal;
            gainOut = outGoal;
            for (auto &q : ctrl)
                q.amp = q.ampGoal;
            initial = false;
        }
        glide(gainIn, inGoal, dt * 1400);
        glide(gainOut, outGoal, dt * 1400);
        int centre = pos - delay;
        float level = 0, complex = 0;
        for (int j = 0; j < channels; ++j) {
            auto &ch = c[j];
            ch.ring[pos] = safe(data[j][n]);
            level = std::max(level, std::abs(ch.ring[pos]) * gainIn);
            complex = std::max(complex, ch.complexity(centre, lag, dt * 28));
        }
        // Stereo-linked detector sees the incoming attack before the delayed dry path.
        lp(fast, level, dt / (level > fast ? .0006f : .022f));
        lp(slow, level, dt / .065f);
        peak = std::max(fast, peak * (1 - release));
        hit = std::max(unit((fast - 1.42f * slow) / (fast + .00003f) * 2), hit * (1 - dt / .052f));
        float falling = unit(2.3f * (peak - fast) / (peak + .00002f)) * (1 - hit);
        lp(tail, falling, falling > tail ? attack : release);
        float dynamic = (1 - hit * p[Transient] * .01f) * (1 - p[Decay] * .01f * (1 - tail));
        dynamic *= 1 + p[Harmonic] * .01f * (1.55f * complex - .65f);
        float wet = unit(p[Mix] * .01f * dynamic);
        float shared = common.next(), other = independent.next();
        float before = 0, after = 0, y[2]{}, raw[2]{};
        for (int j = 0; j < channels; ++j) {
            Channel &ch = c[j];
            auto &q = ctrl[j];
            float rho = 1 - decorrelate;
            float u = j ? rho * shared + std::sqrt(1 - rho * rho) * other : shared;
            raw[j] = ch.history(centre);
            float x = raw[j] * gainIn;
            float ws = ch.wave.run(x, q.tick, u, d, s);
            float move = mix(c[0].drift, c[j].drift, decorrelate);
            float f = unit(.01f * p[Freq] + move * .0016f * p[Drift] + (j ? .009f : -.009f) * width);
            float txt = ch.texture.run(x, u, dt, d, s, q.cross, f);
            // Negative damping near maximum resonance, softly stabilised by resonator energy.
            float radius = ch.fm.b * ch.fm.b + ch.fm.l * ch.fm.l;
            float damping = 1.6f * (1 - s) * (1 - s) + .072f * (radius - 1) * unit((s - .85f) * 8);
            float drive = u * q.excite * (1 - unit((s - .96f) * 25));
            if (s > .98f && radius < 1.e-9f)
                ch.fm.b = .12f;
            ch.fm.run(drive, q.g, damping);
            glide(q.amp, q.ampGoal, dt * 1400);
            float fm = ch.read(centre, q.amp * std::tanh(ch.fm.l)) * gainIn;
            float mod = ch.pd.run(x, q.g, .67f);
            float pd = ch.read(centre, .94f * delay * d * d * std::tanh(2.6f * mod)) * gainIn - s * x;
            float effect = weights[0] * ws + weights[1] * txt + weights[2] * fm + weights[3] * pd;
            // Tilt and bass management affect only the wet branch.
            float tone = .014f * (p[Tone] - 50);
            effect += tone * (effect - 2 * lp(ch.bright, effect, dt / (dt + .00014f)));
            float delta = effect - x;
            float k = unit(p[Bass] / 25);
            float low = lp(ch.bass, delta, hp);
            delta -= k * (2 * low - lp(ch.slope, low, hp));
            y[j] = x + wet * delta;
            before += x * x;
            after += y[j] * y[j];
        }
        lp(reference, before, dt * 3);
        lp(result, after, dt * 3);
        float ratio = std::clamp(std::sqrt((reference + 1.e-7f) / (result + 1.e-7f)), .56f, 1.78f);
        lp(compensation, ratio, dt * 5);
        float active = (1 - p[Bypass]) * (1 - p[Momentary] * (1 - p[Gate]));
        float scale = gainOut * mix(1, compensation, p[Match]);
        for (int j = 0; j < channels; ++j) {
            float sample = safe(y[j] * scale);
            sample = mix(sample, limit(sample), p[Protect]);
            data[j][n] = active == 1 ? sample : raw[j] + active * (sample - raw[j]);
            activity = std::max(std::abs(data[j][n] - raw[j]), activity * (1 - dt * 9));
        }
        pos = (pos + 1) & 2047;
    }
}
} // namespace fr
