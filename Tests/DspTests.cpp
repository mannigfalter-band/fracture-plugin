// SPDX-FileCopyrightText: 2026 FRACTURE contributors
// SPDX-License-Identifier: AGPL-3.0-only

#include "Engine.h"
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <vector>
using namespace fr;
void check(bool b, const char *why) {
    if (!b) {
        std::cerr << "FAIL " << why << std::endl;
        std::exit(1);
    }
}
using V = std::vector<float>;
double energy(const V &x) {
    double e = 0;
    for (float a : x)
        e += a * a;
    return e;
}
V render(V x, int fs, Params p, int block = 64) {
    Engine e;
    e.prepare(fs, p);
    for (int n = 0; n < int(x.size()); n += block)
        e.process(x.data() + n, nullptr, std::min(block, int(x.size()) - n), p);
    return x;
}
constexpr double tau = 6.28318530718;
int main() {
    for (int fs : {44100, 48000, 88200, 96000}) {
        V x(fs), chord(fs), impulse(fs);
        impulse[0] = .5f;
        for (int i = 0; i < fs; ++i) {
            double t = tau * i / fs;
            x[i] = .32 * std::sin(220 * t);
            for (double f : {82.41, 92.5, 123.47, 155.56, 220., 329.63})
                chord[i] += .084 * std::sin(f * t);
        }
        Params p{};
        p[Mix] = 100;
        p[Tone] = 50;
        p[Attack] = 10;
        p[Release] = 10;
        p[Algo] = 3;
        p[Shape] = 100;
        check(energy(render(x, fs, p)) < 1.e-10, "through-zero null");
        p[Bypass] = 1;
        V delayed = render(impulse, fs, p, 1);
        check(delayed[std::lround(.002 * fs)] == .5f && energy(delayed) == .25, "PDC");
        p[Bypass] = 0;
        p[Algo] = 1;
        p[Shape] = 0;
        p[Freq] = 50;
        p[Depth] = 92;
        auto full = render(x, fs, p);
        V small = x;
        for (auto &a : small)
            a *= .01f;
        auto quiet = render(small, fs, p);
        for (int i = 0; i < fs; ++i)
            quiet[i] = quiet[i] * 100 - full[i];
        check(energy(quiet) < energy(full) * 1.e-8, "texture gain invariance");
        p[Harmonic] = 100;
        p[Mix] = 50;
        auto amount = [&](V a) {
            auto effect = render(a, fs, p);
            p[Bypass] = 1;
            auto dry = render(a, fs, p);
            p[Bypass] = 0;
            for (int i = 0; i < fs; ++i)
                effect[i] -= dry[i];
            return energy(effect) / energy(dry);
        };
        double single = amount(x), stack = amount(chord);
        check(stack > single * 1.5, "chord sensitivity");
        double worstJump = 0;
        for (int alg = 0; alg < 4; ++alg) {
            p = programs[alg == 0 ? 2 : alg == 1 ? 3 : alg == 2 ? 6 : 11];
            check(render(chord, fs, p, 7) == render(chord, fs, p, 1024), "block deterministic");
            p[Spread] = 0;
            V a = x, b = x;
            Engine e;
            e.prepare(fs, p);
            e.process(a.data(), b.data(), fs, p);
            check(a == b, "mono linked");
            e.prepare(fs, p);
            a = x;
            b = V(fs);
            e.process(a.data(), b.data(), fs, p);
            check(energy(b) == 0, "no crosstalk");
            for (int dst = 0; dst < 4; ++dst) {
                e.prepare(fs, p);
                auto next = p;
                next[Algo] = dst;
                a = x;
                e.process(a.data(), nullptr, fs / 2 + 21, p);
                int at = fs / 2 + 21;
                e.process(a.data() + at, nullptr, fs - at, next);
                worstJump = std::max(worstJump, std::abs(double(a[at] - a[at - 1])));
                auto unchanged = render(x, fs, p);
                check(std::abs(a[at] - unchanged[at]) < .009f, "switch residual");
            }
        }
        Random rng{59};
        float pink[3]{}, maximum = 0;
        for (int size : {1, 16, 63, 128, 257, 512, 1024}) {
            Engine e;
            p = programs[0];
            e.prepare(fs, p);
            float l[1024], r[1024];
            for (int n = 0; n < fs; n += size) {
                for (int k = 0; k < Count; k++)
                    p[k] = rng.next() > 0 ? specs[k].lo : specs[k].hi;
                p[Protect] = 1;
                p[Momentary] = p[Bypass] = 0;
                p[Algo] = (n / size) % 4;
                for (int i = 0; i < size; ++i) {
                    float u = rng.next();
                    l[i] = u * 5;
                    r[i] = lp(pink[0], u, .01f) * 6 + lp(pink[1], u, .1f) * 2 + lp(pink[2], u, .5f);
                }
                if (!n) {
                    l[0] = NAN;
                    r[0] = INFINITY;
                    p[Freq] = NAN;
                }
                e.process(l, r, size, p);
                for (int i = 0; i < size; ++i) {
                    check(std::isfinite(l[i]) && std::isfinite(r[i]) &&
                              std::max(std::abs(l[i]), std::abs(r[i])) <= .981,
                          "extremes");
                    maximum = std::max(maximum, std::abs(l[i]));
                }
            }
        }
        Engine bench;
        bench.prepare(fs, programs[6]);
        auto t = std::chrono::steady_clock::now();
        for (int i = 0; i < 6; ++i) {
            V a = x, b = chord;
            for (int n = 0; n < fs; n += 64)
                bench.process(a.data() + n, b.data() + n, std::min(64, fs - n), programs[6]);
        }
        double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count();
        std::cout << fs << " Hz | " << bench.latency() << " samples | chord/single " << stack / single
                  << " | switch step " << worstJump << " | peak " << maximum << " | stereo 64 CPU "
                  << 100 * seconds / 6 << "%\n";
    }
}
