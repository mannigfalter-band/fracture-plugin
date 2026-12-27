# Build, Installation und Tests

## Apple Silicon

Voraussetzungen sind ein C++17-Compiler aus den Apple Command Line Tools oder Xcode, CMake ab 3.22 und Ninja. Das Skript setzt als Deployment Target macOS 12.0. Getestet wurde lokal auf einem Apple M1.

```sh
git clone https://github.com/mannigfalter-band/fracture-plugin.git
cd fracture-plugin
./Scripts/build.sh
```

Für den ersten Build lädt CMake JUCE 8.0.18-security vom offiziellen GitHub-Repository und prüft das Archiv per SHA-256. Für einen Offline-Build eine vorhandene JUCE-Kopie angeben.

```sh
./Scripts/build.sh -DFR_JUCE_DIR=/pfad/zu/JUCE
```

Der [Build](../Scripts/build.sh) signiert beide Bundles lokal ad hoc, prüft die Signatur und lädt die erzeugten Dateien in einen JUCE-Testhost. Er verändert die installierten Plug-ins nicht. Eine Developer-ID-Signatur und Notarisierung sind nicht enthalten.

Bei geschlossener DAW das vollständige Bundle des gewünschten Formats in den persönlichen Plug-in-Ordner kopieren. Eine ältere Version vorher sichern.

| Bundle | Zielordner |
|---|---|
| `Release/VST3/FRACTURE.vst3` | `~/Library/Audio/Plug-Ins/VST3/` |
| `Release/AU/FRACTURE.component` | `~/Library/Audio/Plug-Ins/Components/` |

In Live 12 das gewünschte Format aktivieren und bei Bedarf neu scannen. Max for Live wird nicht benötigt. Für die bereits registrierte AU lautet der Prüfaufruf `auval -strict -v aufx Frct Mnft`. Das optionale Skript `./Scripts/auval.sh` prüft die lokale AU über eine temporäre Kopie im persönlichen Components-Ordner. Es bricht bei vorhandener Installation ab und entfernt die Testkopie beim Verlassen.

## Testumfang

* DSP prüft vier Abtastraten von 44,1 bis 96 kHz, verschiedene Blockgrößen, Kanaltrennung, Latenz, Algorithmuswechsel und Extremwerte.
* Articulation prüft Anschlag, Ausklang, Bassschutz, Momentary, Resonanz und Samplertakt. Polarity protokolliert drei Polaritätsmodelle.
* EditorState prüft die zwölf Werksprogramme und A/B-Zustände. Die Testbilder liegen in `build/Docs/`.
* Der Testhost lädt die AU und das VST3 einzeln, vergleicht deren Ausgabe mit dem DSP-Kern und prüft Mono, Stereo, Automation, Zustand und Editor.

Diese Tests ersetzen keine Bühnenprobe. Andere Plattformen, Langzeitbetrieb, Controller-Mappings und das Wiederöffnen kompletter DAW-Projekte sind für diese Veröffentlichung nicht validiert.

## Eigenes Audiomaterial

Der Offline-Renderer verarbeitet Stereo als verschachtelte 32-Bit-Fließkommazahlen in Little-Endian-Reihenfolge. Er gleicht die gemeldete Latenz aus und erhält die Länge. Für zusätzlichen Nachklang am Eingang Stille anfügen. Presets 1–12 folgen der [Tabelle](../README.md#werkspresets). Beispiel mit FFmpeg und Preset 4 nach dem macOS-Build im Projektordner.

```sh
ffmpeg -i input.wav -ar 48000 -ac 2 -f f32le input.f32
build/render 48000 4 input.f32 output.f32
ffmpeg -f f32le -ar 48000 -ac 2 -i output.f32 -c:a pcm_s24le output.wav
```

Die optionalen Vergleichsskripte verwenden Python 3, NumPy und FFmpeg. Im angegebenen Ordner werden eigene Stereoaufnahmen mit den Namen `Piano.mp3` (mindestens 76 s), `A-Gitarre.mp3` (mindestens 39 s) und `E-Gitarre.mp3` (mindestens 81 s) erwartet. Die Ausschnitte ab Sekunde 54, 24 und 62 sollten hörbares Material enthalten. Das Skript setzt den Spitzenpegel je Eingang auf −6 dBFS und schreibt WAVs nach `Renders/`. Vorhandene gleichnamige Ausgaben werden ersetzt. Die Player enthalten das Audio direkt in der HTML-Datei.

```sh
python3 Scripts/render.py /pfad/zu/aufnahmen
python3 Scripts/player.py
```

Für den zusätzlichen Kettenvergleich vor dem Rendern [PALIMPSEST](https://github.com/mannigfalter-band/palimpsest-plugin) als `../PALIMPSEST` neben FRACTURE auschecken. Der Build des Plug-ins selbst benötigt PALIMPSEST nicht.
