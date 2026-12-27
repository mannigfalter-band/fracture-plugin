// SPDX-FileCopyrightText: 2026 FRACTURE contributors
// SPDX-License-Identifier: AGPL-3.0-only

#include "../../PALIMPSEST/Source/Engine.h"
#include "../Source/Engine.h"
#include <fstream>
#include <iostream>
#include <vector>
using Buffer = std::vector<float>;
void memory(Buffer &x, Buffer &y) {
    auto preset = pal::effective(pal::programs[3], 3);
    pal::Engine e;
    e.prepare(44100, preset);
    e.process(x.data(), y.data(), int(x.size()), preset);
}
void fracture(Buffer &x, Buffer &y) {
    fr::Engine e;
    auto p = fr::programs[3];
    e.prepare(44100, p);
    auto n = x.size();
    for (auto *a : {&x, &y})
        a->resize(n + e.latency());
    e.process(x.data(), y.data(), int(x.size()), p);
    for (auto *a : {&x, &y})
        a->erase(a->begin(), a->begin() + e.latency());
}
int main() {
    Buffer left, right;
    float frame[2];
    while (std::cin.read((char *)frame, sizeof frame)) {
        left.push_back(frame[0]);
        right.push_back(frame[1]);
    }
    if (left.empty())
        return 1;
    for (int k = 0; k < 3; ++k) {
        Buffer x = left, y = right;
        if (k == 2)
            fracture(x, y);
        memory(x, y);
        if (k == 1)
            fracture(x, y);
        std::ofstream out("build/chain" + std::to_string(k) + ".f32", std::ios::binary);
        for (size_t i = 0; i < x.size(); ++i) {
            frame[0] = x[i];
            frame[1] = y[i];
            out.write((char *)frame, sizeof frame);
        }
        if (!out)
            return 2;
    }
}
