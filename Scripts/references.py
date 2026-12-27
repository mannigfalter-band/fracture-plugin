# SPDX-FileCopyrightText: 2026 FRACTURE contributors
# SPDX-License-Identifier: AGPL-3.0-only

import glob, numpy as np, subprocess

for f in sorted(glob.glob("*.wav")):
    x = np.frombuffer(
        subprocess.check_output(
            ["ffmpeg", "-loglevel", "error", "-i", f, "-f", "f32le", "-"]
        ),
        "<f4",
    )
    a = x[: len(x) // 4410 * 4410].reshape(-1, 4410)
    p = np.abs(np.fft.rfft(a * np.hanning(4410))) ** 2
    p = p[p.sum(1) > p.sum(1).max() * 1e-4]
    p /= p.sum(1)[:, None]
    print(
        f,
        round(len(x) / 44100, 2),
        round(10 * np.log10(np.mean(x * x)), 2),
        round(max(abs(x)), 3),
        np.round(np.percentile(p @ np.arange(0, 22051, 10), [10, 50, 90])),
        np.round(np.percentile(p[:, 500:].sum(1) * 100, [50, 90]), 3),
    )
