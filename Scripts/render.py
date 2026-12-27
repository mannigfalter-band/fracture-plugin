#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 FRACTURE contributors
# SPDX-License-Identifier: AGPL-3.0-only

"""Create sample-aligned 24-bit excerpts from the three local recordings."""
from pathlib import Path
import numpy as np
import subprocess as sp
import os, sys, re

os.chdir(Path(__file__).resolve().parents[1])
folder = (
    Path(sys.argv[1]).expanduser() if len(sys.argv) > 1 else Path.home() / "Downloads"
)
out = Path("Renders")
out.mkdir(exist_ok=True)
sr = 44100
names = ["Dry"] + re.findall(
    '"([^"]+)"', Path("Source/Engine.h").read_text().split("names[]")[1].split(";")[0]
)
sets = [
    ("Piano", 54, 22, [1, 2, 3, 4]),
    ("A-Gitarre", 24, 15, [5, 6, 7, 8]),
    ("E-Gitarre", 62, 19, [9, 10, 11, 12]),
]


def ff(*args):
    return sp.check_output(["ffmpeg", "-loglevel", "error", "-y", *map(str, args)])


def file(src, i):
    return out / (src + "-" + names[i].replace(" ", "-") + ".wav")


def render(x, i):
    x.astype("<f4").tofile("build/input.f32")
    sp.run(
        ["build/render", str(sr), str(i), "build/input.f32", "build/output.f32"],
        check=True,
    )
    y = np.fromfile("build/output.f32", "<f4").reshape(-1, 2)
    assert x.shape == y.shape and np.isfinite(y).all() and np.abs(y).max() < 0.981
    return y


def save(f, y):
    y.astype("<f4").tofile("build/audio.f32")
    ff(
        "-f",
        "f32le",
        "-ar",
        sr,
        "-ac",
        2,
        "-i",
        "build/audio.f32",
        "-c:a",
        "pcm_s24le",
        f,
    )


def rms(y):
    return 10 * np.log10(max(1.0e-30, np.mean(y * y)))


def stats(src, i, x, y):
    diff = "–" if not i else f"{rms(y-x)-rms(x):.2f}"
    return f"| {src} | {names[i]} | {20*np.log10(np.abs(y).max()):.2f} | {rms(y):.2f} | {diff} | {rms(y.mean(axis=1))-rms(y):.2f} |"


report = [
    "# FRACTURE · Aufnahmen",
    "",
    "Stereo 44,1 kHz PCM 24 Bit, gemeinsame Absenkung je Quelle auf −6 dBFS Peak, 15 ms Ein- und 150 ms Ausblendung. Kein nachträglicher Pegelabgleich. Differenz ist RMS von Ausgang minus Dry relativ zu Dry. Mono ist der RMS-Verlust beim Mitteln der Kanäle relativ zum Stereo-RMS.",
    "",
    "| Quelle | Preset | Peak dBFS | RMS dBFS | Differenz dB | Mono dB |",
    "|---|---|---:|---:|---:|---:|",
]
for src, start, length, ids in sets:
    raw = np.frombuffer(
        ff("-i", folder / (src + ".mp3"), "-ac", 2, "-ar", sr, "-f", "f32le", "-"),
        "<f4",
    ).reshape(-1, 2)
    x = raw[sr * start : sr * (start + length)].copy()
    x *= 10 ** (-6 / 20) / np.abs(x).max()
    for n, sign in [(int(0.015 * sr), 1), (int(0.15 * sr), -1)]:
        x[::sign][:n] *= np.linspace(0, 1, n)[:, None]
    for i in [0] + ids:
        y = render(x, i) if i else x
        save(file(src, i), y)
        report.append(stats(src, i, x, y))
    if "--full" in sys.argv:
        for i in ids:
            y = render(raw, i)
            print("full", stats(src, i, raw, y), flush=True)
Path("Docs/Audio.md").write_text("\n".join(report) + "\n")
# Optional dual-engine comparison, both dry inputs start at sample zero.
if Path("../PALIMPSEST/Source/Engine.cpp").is_file():
    sp.run(
        [
            "clang++",
            "-O3",
            "-std=c++17",
            "Tests/Chains.cpp",
            "Source/Engine.cpp",
            "../PALIMPSEST/Source/Engine.cpp",
            "-o",
            "build/chains",
        ],
        check=True,
    )
    piano = (
        np.frombuffer(ff("-i", file("Piano", 0), "-f", "f32le", "-"), "<f4")
        .copy()
        .reshape(-1, 2)
    )
    piano[16 * sr :] = 0
    piano[16 * sr - 4410 : 16 * sr] *= np.linspace(1, 0, 4410)[:, None]
    sp.run(["build/chains"], input=piano.tobytes(), check=True)
    layers = [
        np.fromfile(f"build/chain{i}.f32", "<f4").reshape(-1, 2) for i in range(3)
    ]
    gain = min(1, 0.86 / np.max(np.abs(layers)))
    for name, signal in zip(
        ["Dissolve", "Dissolve-Wounded", "Wounded-Dissolve"], layers
    ):
        assert np.isfinite(signal).all() and signal.shape == piano.shape
        signal[-sr:] *= np.linspace(1, 0, sr)[:, None]
        save(out / ("Chain-" + name + ".wav"), signal * gain)
    print("Chain gain", gain)
