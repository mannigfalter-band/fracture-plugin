# Architektur und Klangentwicklung

Die technische Grundlage ist das [Stereo-Friksjon-Handbuch](https://pladaskelektrisk.com/wp-content/uploads/2026/10/STEREO_FRIKSJON-User-Manual-ENG.pdf). [Produktseite mit Aufnahmen](https://pladaskelektrisk.com/product/stereo-friksjon/) · [Handbücher einschließlich Baklengs](https://pladaskelektrisk.com/manuals/)

Unter einem intimen Piano genügt ein einzelner bewegter Gitarrenton. Wenn das Piano selbst die Spannung übernimmt, soll sich die Bearbeitung vor allem im Akkord und Nachklang öffnen. Der optionale Kettenvergleich verwendet dafür die Szene Dissolve aus PALIMPSEST. Es gibt keine Abhängigkeit zwischen den installierten Plug-ins.

## Quellen und Grenzen

Die Beschreibungen unter „Handbuch“ paraphrasieren die Seiten 1 und 2. Die restlichen Formeln, Kennlinien, Zeiten und Parameterwerte sind eigene Entscheidungen. Seite 3 behandelt Inbetriebnahme und Support. Die Aufnahmen zeigen keinen synchronen trockenen Eingang und keine vollständigen Reglerverläufe. Sie erlauben keine eindeutige Identifikation der Schaltung.

Die folgenden Messungen stammen aus den vier vollständigen Hersteller-WAVs. Mono, 44,1 kHz. Scripts/references.py im separaten Ordner mit diesen vier Originaldateien ausführen. Leistungsspektrum aus 100-ms-Hann-Fenstern, nur Fenster innerhalb von 40 dB des lautesten Fensters. Schwerpunkt als 10., 50. und 90. Perzentil. Letzte Spalte als 90. Perzentil des Leistungsanteils ab 5 kHz.

| Demo | Dauer in s | RMS dBFS | Schwerpunkt in Hz | ab 5 kHz |
|---|---:|---:|---|---:|
| [Wave mit Hall](https://pladaskelektrisk.com/wp-content/uploads/2026/10/WS_reverb.wav) | 123,68 | −29,56 | 364 / 652 / 1160 | 3,485 % |
| [Texture](https://pladaskelektrisk.com/wp-content/uploads/2026/10/TXT_guitar.wav) | 116,47 | −38,34 | 220 / 408 / 722 | 0,199 % |
| [FM](https://pladaskelektrisk.com/wp-content/uploads/2026/10/FM_guitar.wav) | 178,62 | −41,74 | 124 / 257 / 486 | 0,308 % |
| [Phase](https://pladaskelektrisk.com/wp-content/uploads/2026/10/PD_guitar.wav) | 42,83 | −45,19 | 224 / 317 / 1126 | 1,672 % |

Der hohe Anteil oberer Frequenzen im Wave-Beispiel und der geringere Anteil bei Texture regen eine unterschiedliche Behandlung an. Beim Sampler bleiben Spiegelungen absichtlich offen. Bei Texture wird der Polwechsel geglättet. Instrument, Anschlag und Hall sind Störgrößen für diesen Vergleich.

## Texture

**Handbuch** beschreibt pegelarme Abhängigkeit, Polaritätsmanipulation zwischen statisch und zufällig, einen Übergang in oktavartige bzw. ringmodulationsähnliche Klänge und die Weiche. In der Mitte arbeitet der Effekt breitbandig. Links bleiben die Höhen, rechts die Tiefen zunehmend sauber.

**Entscheidung** nach drei Ansätzen. Die Messung aus Tests/Polarity.cpp verwendet 220 Hz, dann zusätzlich 247 Hz und schließlich auch 330 und 415 Hz. Angaben als RMS-Änderung und RMS der ersten Differenz relativ zum Ausgang. Letzteres ist ein Indikator für schnelle Änderungen.

| Modell | Einzelton | Sekunde | Vierklang |
|---|---|---|---|
| Betrag ohne DC | −7,25 dB / 0,0664 | −5,38 / 0,0570 | −4,82 / 0,0708 |
| Zufallsvorzeichen pro Halbwelle | 0,00 / 0,0287 | 0,00 / 0,0305 | 0,00 / 0,0407 |
| Verzögerter Polaritätsverlauf mit Hüllkurve | −2,82 / 0,0676 | −1,11 / 0,0592 | −0,46 / 0,0744 |

Betragsbildung verdoppelt beim Sinus die Frequenz sehr direkt. Die zufällige Variante zerlegt die Periodizität und verteilt Energie auch nach unten. Ein kleineres Differenzmaß bedeutet hier keine stabilere Tonhöhe. Der dritte Ansatz bewahrt mehr Pegel beim Vierklang und reagiert auf die zeitliche Überlagerung. Der Pegelvergleich enthält den festen Faktor 1,52 des dritten Modells. Die ersten beiden sind reine Vergleichsmodelle. Getrennte Blindhörtests der Modelle stehen aus.

Mit normierten Reglern d, f und s gilt in Source/Texture.h näherungsweise

    h = LP_0.22ms(x)
    a = Hüllkurve(|x|, 1.5 ms, 34 ms)
    m = clamp(3.2 (0.36 x + 0.64 h) / (a + ε), −1, 1)
    z = x ((1−s) m + s r)
    Δ = d (1.52 DCBlock(z) − x)

r wird bei jedem Nulldurchgang neu aus ±1 gewählt. Die Führungsgröße h trägt kurze Signalgeschichte in die Vorzeichenentscheidung. Skalieren von x skaliert a und h mit. Die nichtlineare Strecke wird einschließlich Zwischenwert doppelt ausgewertet und mit [1,2,1]/4 zurückgeführt. Das mindert scharfe Kanten, ist kein bandbegrenztes Studio-Oversampling. Der Weichenanteil filtert nur Δ. Links wird LP(Δ), rechts Δ−LP(Δ) zum Original addiert. Beide Seiten durchlaufen 20 Hz bis rund 20 kHz, in der Mitte und an den Enden wird weich überblendet.

## Wave Sampler

**Handbuch** nennt 0 bis 22 kHz als virtuelle Rate, die drei Mischpositionen und drei stufenlos verbundene Interpolationsarten.

**Umsetzung** mit Phasenakkumulator und logarithmischer Rate 40 · 550^f Hz. Der Mindestwert 40 Hz verhindert eine eingefrorene Gleichspannung bei gestopptem Takt. Der Phasenüberlauf übernimmt die aktuelle Probe. Variante 1 interpoliert zwischen den letzten zwei übernommenen Werten, Variante 2 mittelt über das Taktfenster mit Zufallsgewichten 0,002 + (1+u)², Variante 3 hält den jüngsten Wert. Für d ≤ 0,5 gilt (1−2d)x + 2d·z, darüber z−(2d−1)x. Die Differenzrichtung ist bewusst so gewählt, dass d=0,75 keine reine Trockenstimme ergibt. Spiegel entstehen bei |k·Rate ± Eingangsfrequenz|. Kein Anti-Aliasing vor dem Halten. Die virtuelle Uhr kann zusätzlich hörbare Verzögerung verursachen.

## Noise FM

**Handbuch** nennt weißes Rauschen, Bandpass, etwa 6–6000 Hz und Selbstoszillation bei maximaler Resonanz.

**Umsetzung** mit trapezoidalem Zustandsvariablenfilter, g = tan(π·6·1000^f / fs). Das Integral des Bandpasses ist der Tiefpasszustand l. Die Ableitung des Leseversatzes folgt damit dem Bandpass. Gelesen wird mit kubischer Interpolation bei n−D + 0,85 D d² tanh(l)/(1+0,00085·Hz). Die Begrenzung hält den Lesezeiger innerhalb des Speichers. Bei hoher Resonanz sinkt die Rauschanregung bis null. Eine amplitudenabhängig negative Dämpfung unterhalb des Einheitsradius speist die Oszillation, oberhalb bremst sie. Ohne Eingang erzeugt sie kein hörbares Trägersignal.

## Phase Distortion

**Handbuch** nennt bandpassgefilterte Selbstmodulation, die Mischung mit Through-Zero und vollständige Auslöschung bei Tiefe null und maximalem Shape.

**Umsetzung** mit demselben Filtertyp, angeregt durch das Eingangssignal. Mit b = BP(x) gilt y = x[n−D + 0,94 D d² tanh(2,6 b)] − s·x[n−D]. Der Versatz kann beide Vorzeichen annehmen und die lokale Lesegeschwindigkeit kann sich umkehren. Die Auslöschung gilt am reinen Effektausgang. Zum Test Mix und Shape 100, Depth 0, Tone 50, Bass, Transient, Harmonic und Decay aus. Kubische Interpolation mindert Lesefehler. Extreme FM und Phase können hörbar aliasen.

## Gemeinsame Infrastruktur

C++17, JUCE, CMake und Ninja folgen PALIMPSEST. Dessen getrennte Engine, Tests, JUCE-Host, Drehregler, Farben und Offline-Player dienten als Ausgangspunkt. FRACTURE hat eigene Parameter-IDs, eigenes State-XML, Bundle de.mannigfalter.fracture und AU-Kennung aufx Frct Mnft. Der Test für die Ketten bindet zusätzlich die eigenständige PALIMPSEST-Engine ein. Beide Audio-Bundles sind unabhängig.

* Plugin.cpp liest atomare Parameter einmal je Block. Keine Heap-Operation, Sperre oder GUI-Nachricht im eigenen processBlock. Die Anzeige fragt atomar mit 30 Hz ab. Ein Echtzeit-Tracing der gesamten Host-Kette steht aus.
* Engine.cpp hält alle vier Algorithmen warm. Parameter folgen mit 8 ms, Algorithmusgewichte mit 6 ms Zeitkonstante. Teurere Koeffizienten werden alle 16 Samples aktualisiert. Je Kanal gibt es 2048 feste Ringpufferplätze. D entspricht gerundeten 2 ms. Stereo nutzt eigene Audiopfade und gekoppelte Detektoren.
* Bass Protect filtert die Differenz zweimal hochpassartig. Anschläge erkennt das Verhältnis von schneller und langsamer Amplitude mit 2 ms Vorschau. Die Differenz eines fallenden Spitzenwerts zur schnellen Hüllkurve steuert Decay. Komplexität nutzt den normierten Vorhersagefehler der Sinusidentität x[n]+x[n−2h] = k x[n−h] mit h ≈ 0,45 ms und gleitender Regression. Obertöne und Rauschen können ebenfalls ansprechen. Kein Akkorderkenner.
* Spread verstimmt f gegensinnig bis ±0,009. Für die Rauschquellen gilt ρ = 1−Spread·(1−Correlation), rechts ρu + √(1−ρ²)v. Drift bewegt f langsam mit geglätteten Zufallszielen. Feste Xorshift-Seeds beginnen bei prepare/reset neu. Die Zufallsfolge ist für identischen Start reproduzierbar. Die Audio-Korrelation hängt zusätzlich vom Material ab.
* Eingänge werden auf endliche Werte begrenzt. Peak Protect beginnt bei 0,84 und nähert sich 0,98. Es ist kein True-Peak-Limiter. Bypass und losgelassenes Momentary führen zum verzögerten Original. Eingangs- und Ausgangstrim werden dabei übergangen.
* Persistiert werden alle 23 Hostparameter, beide Klangspeicher, deren Basispresets und die aktive Seite. Bypass, Momentary und Hold sind global. Audiohistorie, laufende Detektoren, Zufallsposition, Fenstergröße und Editoransicht sind flüchtig. Beim erneuten Öffnen ist keine samplegenaue Fortsetzung mitten in einem Ausklang vorgesehen.
