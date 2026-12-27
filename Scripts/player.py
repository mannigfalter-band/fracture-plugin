# SPDX-FileCopyrightText: 2026 FRACTURE contributors
# SPDX-License-Identifier: AGPL-3.0-only

from pathlib import Path
import base64, json, os, re

os.chdir(Path(__file__).resolve().parents[1])
names = re.findall(
    '"([^"]+)"', Path("Source/Engine.h").read_text().split("names[]")[1].split(";")[0]
)
sources = [
    (
        "Piano",
        "Piano",
        22,
        0,
        "Achte auf den Anschlag und die tiefe Resonanz ab Sekunde 4.",
    ),
    (
        "A-Gitarre",
        "A-Gitarre",
        15,
        4,
        "Vergleiche bei den offenen Akkorden die Obertöne und das Tonhöhenflattern.",
    ),
    (
        "E-Gitarre",
        "E-Gitarre",
        19,
        8,
        "Im Ausklang ab Sekunde 12 wird der Unterschied zwischen den Texturen hörbar.",
    ),
    (
        "Chain",
        "Mit PALIMPSEST",
        22,
        12,
        "Gleiche Klavierphrase mit sechs Sekunden Nachklang. Bei 2 verarbeitet FRACTURE auch die Grains.",
    ),
]
if not all(Path(f"Renders/Chain-{s}.wav").is_file() for s in
           ("Dissolve", "Dissolve-Wounded", "Wounded-Dissolve")):
    sources = [entry for entry in sources if entry[0] != "Chain"]

for key, title, seconds, start, hint in sources:
    labels = ["Dry"] + names[start : start + 4]
    stems = [s.replace(" ", "-") for s in labels]
    if key == "Chain":
        labels = ["Dissolve", "Dissolve → Wounded Piano", "Wounded Piano → Dissolve"]
        stems = ["Dissolve", "Dissolve-Wounded", "Wounded-Dissolve"]
    wavs = [
        base64.b64encode(Path(f"Renders/{key}-{s}.wav").read_bytes()).decode()
        for s in stems
    ]
    opts = dict(
        TITLE=title,
        TIME=str(seconds),
        TAG="FRACTURE 0.1",
        N=str(len(labels)),
        HINT=hint,
        BUTTONS="".join(
            f'<button aria-pressed="{str(i==0).lower()}"><span>0{i+1}</span>{name}</button>'
            for i, name in enumerate(labels)
        ),
        LINKS="".join(
            f'<a href="FRACTURE-{k}.html">{t}</a>' for k, t, *_ in sources if k != key
        ),
        AUDIO=json.dumps(wavs),
    )
    template = Path("Scripts/player.html").read_text()
    for k, v in opts.items():
        template = template.replace("__" + k + "__", v)
    Path(f"Renders/FRACTURE-{key}.html").write_text(template)
