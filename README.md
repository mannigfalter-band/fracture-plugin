# FRACTURE

**MANNIGFALTER · Stereo Texture Processor · 0.1.0**

FRACTURE kann einen Klavieranschlag klar lassen und erst im Ausklang die Obertöne aufbrechen. Bei Gitarren reicht das Spektrum von leicht angerauten Saiten bis zu metallischen Seitenbändern und digitalem Zerfall. Die vier Algorithmen sind eigenständige Implementierungen, inspiriert vom Pladask Elektrisk Stereo Friksjon.

Audio Unit v2 und VST3 für Apple Silicon · Mono und Stereo · C++17 und JUCE 8 · 12 Presets · 23 automatisierbare Parameter · rund 2 ms gemeldete Latenz

![FRACTURE mit Broken Ivory](Docs/Editor.png)

## Ausprobieren

**Klavier** · Mit Broken Ivory beginnen. Erst einen einzelnen Ton spielen, dann einen Akkord mit einer Sekunde. Mit Wounded Piano vergleichen und unter Advanced die Harmonic Sense zurücknehmen, um zu hören, wie die Signalkomplexität den Effektanteil beeinflusst.

**Gitarre** · Rusted Strings für eine cleane Phrase wählen. Anschließend bei Electric Moth die Frequenz der Modulation anheben. Aus dem leichten Vibrato entstehen zunehmend metallische Seitenbänder.

**Zusammen mit [PALIMPSEST](https://github.com/mannigfalter-band/palimpsest-plugin)** · Wounded Piano vor Dissolve gibt den Grains einen rauen Anschlag. In umgekehrter Reihenfolge bearbeitet FRACTURE auch die wiederholten Fragmente.

## Selbst bauen

Auf einem Apple-Silicon-Mac mit Command Line Tools, CMake ab 3.22 und Ninja baut und prüft das folgende Skript beide Formate. Beim ersten Durchlauf lädt CMake die festgelegte JUCE-Version. Die erzeugten Bundles liegen anschließend in `Release/AU` und `Release/VST3`.

```sh
./Scripts/build.sh
```

Der eigenständige DSP-Kern benötigt nur C++17. Für Tests und Offline-Renderer ohne JUCE genügen CMake und ein Compiler.

```sh
cmake -S . -B build-dsp -DBUILD_PLUGIN=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-dsp --config Release
ctest --test-dir build-dsp -C Release --output-on-failure
```

[Installation, Build und Tests](Docs/BUILD.md) · [DSP und Klangentwicklung](Docs/DSP.md) · [Lizenzen](Docs/THIRD-PARTY.md)

## MC-8 und Spielweise

In Live den Remote-Eingang des Controllers aktivieren und die Parameter im Gerät über Configure hinzufügen. Im MIDI-Zuweisungsmodus mit ⌘M die acht Regler in dieser Reihenfolge belegen. Für verschiedene Songs getrennte Rack-Belegungen oder Sets nutzen. Bei mehrfach belegten absoluten Reglern Pick-Up ausprobieren. FRACTURE beansprucht selbst keine CC-Nummern. Die AU kann Parameter in anderer Reihenfolge auflisten.

| Drehregler | Funktion |
|---|---|
| 1 · Algorithm | Wave Sampler, Texture, Noise FM oder Phase Distortion. |
| 2 · Depth | Stärke im Effektweg. Beim Sampler liegt normales Resampling in der Mitte. |
| 3 · Freq | Virtuelle Rate, Texture-Weiche oder Modulationsfrequenz. Bei Texture rechts der Mitte bleibt der Bass sauber. |
| 4 · Shape | Interpolation, Zufallspolarität, Resonanz oder Auslöschung. |
| 5 · Tone | Klangwaage im Effektweg, 50 % neutral. |
| 6 · Mix | Paralleler Effektanteil. Die dynamischen Funktionen verändern ihn zusätzlich. |
| 7 · Spread | Öffnet die Stereodifferenz. Für gekoppelte Modulation auf null stellen. |
| 8 · Instability | Langsame Frequenzbewegung. Die Geschwindigkeit liegt unter Advanced. |

**A / b** zeigt die aktive Seite groß. Mit A > B zuerst den aktuellen Klang kopieren, dann auf B umschalten und editieren. Das Preset-Menü zeigt die Ausgangsbasis. Der Doppelklick auf einen Regler setzt ihn auf den Startwert von Broken Ivory. A/B und Presetwahl ändern die Klangparameter gemeinsam. Vor dem Vergleich gegebenenfalls das Schreiben von Automation ausschalten.

**Momentary** schaltet die Wirkung auf den gehaltenen Taster HOLD. Dieser kann in Live einem Taster mit getrennten Ein- und Aus-Werten zugewiesen werden. Bypass hat Vorrang. Beim Bypass bleibt der interne Signalweg aktiv und der Originalton zeitlich angeglichen. Der Pegelschutz greift nur im aktiven Signalweg. Für einen neutralen Vergleich Mix auf null, beide Gains auf 0 dB und Match sowie Protect aus.

**Level Match** gleicht die mittlere Leistung vor Output an, begrenzt auf etwa ±5 dB. Peak Protect begrenzt Sample-Spitzen weich. Beim Vergleich bewusst Reserven lassen. Der Strich unter SIGNAL / DELTA zeigt den zeitlichen Verlauf der Änderung inklusive Pegel.

![Erweiterte Bedienung](Docs/Advanced.png)

**Advanced** öffnet die Weiche für Bass Protect (0 Hz aus), Transient Protect und Decay (je 0 % aus). Attack bestimmt, wie rasch der Effekt in der Ausklingphase aufblüht. Release steuert Rücklauf und Gedächtnis des Spitzendetektors. Harmonic Sense reduziert den Effekt für fast sinusförmige Töne und verstärkt ihn bei komplexerem Material. Drift Rate bewegt Instability. Correlation bestimmt bei aufgedrehtem Spread den gemeinsamen Rauschanteil.

## Werkspresets

Werte in Prozent. Alle starten mit Level Match und Peak Protect. [Die vollständigen Zahlenwerte stehen im Feld programs](Source/Engine.h).

| Klang | Algorithmus | Depth | Freq | Shape | Tone | Mix | Spread | Instability | Einsatz |
|---|---|---:|---:|---:|---:|---:|---:|---:|---|
| Broken Ivory | Texture | 41 | 59 | 12 | 53 | 43 | 16 | 10 | Upright unter einer klaren Gitarre |
| Dust on Felt | Texture | 27 | 42 | 29 | 30 | 46 | 12 | 19 | Dunkle, zurückhaltende Klaviermitten |
| Porcelain | Wave | 64 | 69 | 12 | 59 | 34 | 11 | 7 | Helle Einzeltöne über langen Flächen |
| Wounded Piano | Texture | 86 | 55 | 33 | 57 | 65 | 21 | 17 | Sekunden und Septimen im Refrain |
| Rusted Strings | Texture | 48 | 52 | 22 | 47 | 54 | 9 | 12 | Cleanes Picking gegen trockenes Klavier |
| Fractured Glass | Wave | 79 | 51 | 59 | 57 | 52 | 24 | 16 | Offene Saiten und Spiegelfrequenzen |
| Hollow Steel | FM | 76 | 78 | 97 | 61 | 55 | 14 | 9 | Metallischer Kontrast zum tiefen Piano |
| Electric Moth | FM | 49 | 12 | 68 | 54 | 64 | 52 | 62 | Lebendige Tonhöhe auf stehenden Noten |
| Monolith | Phase | 87 | 53 | 43 | 25 | 78 | 19 | 14 | Dunkle, dichte Gitarren |
| Entropy | Wave | 55 | 31 | 77 | 43 | 86 | 46 | 55 | Lange Ausklänge und Loops |
| Beautiful Decay | Phase | 60 | 44 | 21 | 36 | 55 | 29 | 27 | Melodische Gitarrenflächen |
| Disintegration | Phase | 100 | 69 | 93 | 65 | 96 | 58 | 75 | Kurze Akzente mit HOLD |

## License

The standalone C++17 DSP engine in [Engine.h](Source/Engine.h), [Engine.cpp](Source/Engine.cpp) and [Texture.h](Source/Texture.h) is available under the [MIT License](LICENSES/MIT.txt). Preserve the copyright and permission notice when reusing the engine.

The combined plugin, JUCE integration, editor and remaining project files are licensed under [AGPL-3.0-only](LICENSE), subject to the [third-party notices](Docs/THIRD-PARTY.md). Audio recordings are outside this source distribution.

Copyright © 2026 FRACTURE contributors. Portions adapted from PALIMPSEST © 2026 PALIMPSEST contributors.
