// SPDX-FileCopyrightText: 2026 FRACTURE contributors
// SPDX-License-Identifier: AGPL-3.0-only

#include "Texture.h"
#include <cstdio>
int main() {
    for (int n : {1, 2, 4}) {
        fr::Texture t;
        double energy[3]{}, edge[3]{}, last[3]{}, sum = 0;
        float dc = 0, coin = 0, prev = 0;
        unsigned seed = 23;
        for (int i = 0; i < 96000; ++i) {
            float x = 0;
            for (int f : {220, 247, 330, 415}) {
                x += .17f * std::sin(6.28318530718 * f * i / 48000.);
                if ((n == 1 && f == 220) || (n == 2 && f == 247))
                    break;
            }
            seed = 1664525 * seed + 1013904223;
            float u = (seed >> 8) / 8388608.f - 1;
            if ((x < 0) != (prev < 0))
                coin = u < 0 ? -1 : 1;
            prev = x;
            float y[] = {std::abs(x) - fr::lp(dc, std::abs(x), .0026f), x * coin,
                         t.run(x, u, 1.f / 48000, 1, 0, 1, .5f)};
            if (i >= 48000) {
                sum += x * x;
                for (int k = 0; k < 3; ++k) {
                    energy[k] += y[k] * y[k];
                    edge[k] += std::pow(y[k] - last[k], 2);
                    last[k] = y[k];
                }
            }
        }
        printf("%d tones", n);
        for (int k = 0; k < 3; ++k)
            printf(" | %.2f dB / %.4f", 10 * log10(energy[k] / sum), sqrt(edge[k] / energy[k]));
        puts("");
    }
}
