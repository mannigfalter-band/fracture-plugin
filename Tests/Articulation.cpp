// SPDX-FileCopyrightText: 2026 FRACTURE contributors
// SPDX-License-Identifier: AGPL-3.0-only

#include "Engine.h"
#include <cstdlib>
#include <iostream>
#include <vector>
using namespace fr;
using Signal = std::vector<float>;
constexpr int fs = 48000;
constexpr float tau = 6.283185307f;
void require(bool ok, const char *why) {
    if (!ok) {
        std::cerr << why << "\n";
        std::exit(1);
    }
}
Signal delta(Signal x, Params p) {
    Engine e;
    e.prepare(fs, p);
    Signal dry = x;
    e.process(x.data(), nullptr, int(x.size()), p);
    for (int i = e.latency(); i < int(x.size()); ++i)
        x[i] -= dry[i - e.latency()];
    return x;
}
double rms(const Signal &x, double a = 0, double b = 1) {
    double sum = 0;
    for (int i = int(fs * a); i < int(fs * b); ++i)
        sum += x[i] * x[i];
    return std::sqrt(sum / (fs * (b - a)));
}
int main() {
    Signal piano(fs * 4), pad(fs * 4), bass(fs * 4);
    for (int i = 0; i < fs * 4; ++i) {
        float t = float(i) / fs;
        for (int n = 0; n < 4; ++n) {
            float s = t - .21f * n;
            float f = std::array<float, 4>{130.81, 196, 246.94, 293.66}[n];
            if (s >= 0)
                piano[i] += .15f * std::exp(-1.85f * s) *
                            (std::sin(tau * f * s) + .29f * std::sin(2.003f * tau * f * s));
            pad[i] += .12f * std::sin(tau * f * t + .4f * std::sin(4 * t));
        }
        bass[i] = .32f * std::sin(tau * 55 * t);
    }
    auto p = programs[3];
    p[Harmonic] = p[Match] = p[Decay] = p[Transient] = p[Output] = p[Bass] = 0;
    double unprotected = rms(delta(bass, p));
    p[Bass] = 300;
    double protectedBass = rms(delta(bass, p));
    require(protectedBass < .35 * unprotected, "bass separation");
    double onset = rms(delta(piano, p), 0, .022);
    p[Transient] = 100;
    double protectedAttack = rms(delta(piano, p), 0, .022);
    require(protectedAttack < onset * .28, "hammer onset");
    p[Transient] = 0;
    p[Decay] = 100;
    p[Release] = 2000;
    p[Attack] = 160;
    auto decay = delta(piano, p);
    double early = rms(decay, .01, .1) / rms(piano, .01, .1),
           late = rms(decay, 1.3, 1.7) / rms(piano, 1.3, 1.7);
    require(late > early + .12, "decay exposure");
    p[Momentary] = 1;
    require(rms(delta(pad, p)) == 0, "momentary dry");
    p[Gate] = 1;
    p[Decay] = 0;
    require(rms(delta(pad, p)) > .01, "momentary hold");
    for (auto cfg : programs)
        require(rms(delta(pad, cfg)) > .0005, "sustained multitone");
    // Locate the fundamental of the unforced resonator after settling.
    Filter fm;
    fm.b = .12f;
    int crossings = 0;
    float low = 0;
    for (int i = 0; i < 2 * fs; ++i) {
        fm.run(0, std::tan(.5f * tau * 600 / fs), .072f * (fm.l * fm.l + fm.b * fm.b - 1));
        if (i >= fs && low < 0 && fm.l >= 0)
            ++crossings;
        low = fm.l;
    }
    require(std::abs(crossings - 600) <= 1 && std::abs(std::hypot(fm.b, fm.l) - 1) < .01, "FM resonance");
    Sampler wave;
    int ticks = 0;
    for (int i = 0; i < fs; ++i) {
        auto phase = wave.phase;
        wave.run(bass[i], .125f, .2f, .5f, 1);
        if (wave.phase < phase)
            ticks++;
    }
    require(ticks == 6000, "WS clock");
    std::cout << "Bass delta ratio " << protectedBass / unprotected << " attack " << protectedAttack / onset
              << " decay " << early << " -> " << late << " resonance " << crossings << " Hz\n";
}
