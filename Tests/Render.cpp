// SPDX-FileCopyrightText: 2026 FRACTURE contributors
// SPDX-License-Identifier: AGPL-3.0-only

#include "Engine.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
// Stereo interleaved f32le. Keep format conversion outside the audio core.
int main(int argc, char **argv) {
    if (argc != 5) {
        std::cerr << "render <sample rate> <preset 1..12> <input.f32> <output.f32>\n";
        return 1;
    }
    int sr = std::atoi(argv[1]), index = std::atoi(argv[2]) - 1;
    if (sr < 8000 || sr > 384000 || index < 0 || index >= fr::programCount)
        return 1;
    std::ifstream in(argv[3], std::ios::binary);
    if (!in)
        return 2;
    std::ofstream out(argv[4], std::ios::binary);
    fr::Engine e;
    auto p = fr::programs[index];
    e.prepare(sr, p);
    int skip = e.latency();
    auto run = [&](float *a, int n) {
        float l[512], r[512];
        for (int i = 0; i < n; ++i) {
            l[i] = a[2 * i];
            r[i] = a[2 * i + 1];
        }
        e.process(l, r, n, p);
        for (int i = 0; i < n; ++i) {
            a[2 * i] = l[i];
            a[2 * i + 1] = r[i];
        }
        int first = std::min(n, skip);
        skip -= first;
        out.write(reinterpret_cast<char *>(a + 2 * first), 8 * (n - first));
    };
    float a[1024];
    while (in.read(reinterpret_cast<char *>(a), sizeof a) || in.gcount()) {
        if (in.gcount() % 8)
            return 3;
        run(a, int(in.gcount() / 8));
    }
    if (!in.eof())
        return 4;
    for (int n = e.latency(); n > 0; n -= 512) {
        std::fill_n(a, 1024, 0.f);
        run(a, std::min(n, 512));
    }
    return out.flush() ? 0 : 5;
}
