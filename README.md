# GeoDrum 1.1 für FreeGEOS

GeoDrum ist ein Drumcomputer für FreeGEOS (PC/GEOS 2.x und neuer). Er
startet in einem kleinen Fenster und lässt sich frei bis bildschirmfüllend
vergrößern. Alle drei Ansichten zeichnen proportional zur Fenstergröße:

- **Schlagzeug:** ein gezeichnetes Drumset wie in GarageBand – Bass Drum,
  Snare, Hi-Hat, Crash, Ride, zwei Hänge-Toms und Standtom. Jedes
  Instrument lässt sich mit der Maus anklicken (auch ziehend darüber
  gleiten) und leuchtet beim Anschlag auf.
- **Pads:** acht digitale Anschlag-Pads im MPC-Stil für dieselben
  Instrumente, mit Namen und Tastaturbuchstaben. Weiter unten auf einem
  Pad anzuschlagen klingt kräftiger als weiter oben.
- **Sequencer:** das typische Drumcomputer-Raster mit 16 Schritten je
  Spur: oben die acht Schlagzeug-Instrumente, darunter vier
  **Synthesizer-Spuren** (Synth-Bass, Synth-Pluck, Arpeggio und
  Synth-Pad) mit Melodien zur Akkordfolge d-Moll, B-Dur, F-Dur,
  C-Dur. Einfach Schritte einschalten und mit den Drums kombinieren.
  Schritte werden mit der Maus an- und ausgeschaltet, Ziehen malt.
  Der laufende Schritt ist hervorgehoben.

Ein laufendes Muster läuft auch in der Schlagzeug- und Pad-Ansicht
weiter – so kann man mit der Maus oder Tastatur dazu Schlagzeug spielen.

![Schlagzeug](bilder/schlagzeug.png) ![Pads](bilder/pads.png)
![Sequencer](bilder/sequencer.png)

*(Bildschirmfotos aus FreeGEOS unter Basebox, maximiertes Fenster. In
dieser Testumgebung zeigen die Aufnahmen Rot und Blau vertauscht; die
Vorschaubilder sind farbkorrigiert, die Originale liegen in `shots/`.)*

## Installation

`fertig/geodrum.geo` (91.768 Byte, normale Fassung) oder
`fertig/geodrumec.geo` (100.000 Byte, Fehlerprüf-/EC-Fassung) in den
Ordner `WORLD` der FreeGEOS-Installation kopieren und im GeoManager
**GeoDrum** öffnen. Nur eine der beiden Fassungen wird gebraucht.

Zeigt der GeoManager ein altes oder allgemeines Symbol, hilft meist
Ordner aktualisieren bzw. GeoManager neu starten. Das Symbol wird beim
ersten Start automatisch in der Token-Datenbank eingetragen
(Token `GDRM`, Hersteller-ID 16506). Nur wenn ein falsches Symbol
hartnäckig bleibt, die lokale Token-Datenbank zurücksetzen – die
gemeinsame (Shared-)Datenbank bitte nicht löschen.

## Bedienung

**Bedienleiste** unter der Zeichenfläche: *Start/Stopp*, *Tempo*
(60–200 BPM), *Rhythmus* und *Löschen* (Muster leeren).

**Fertige Rhythmen:** Rock (120), Pop (104), Funk (96), Techno (132),
Disco (118) und Ballade (72) – alle mit passenden Synth-Schritten,
Techno/Disco/Pop mit Arpeggio und Synth-Bass, Ballade mit Fläche und
Pluck. Ein Rhythmus lässt sich auch während des Laufs wechseln; Tempo
und Muster werden übernommen. Wer selbst Schritte ändert, bekommt
„Eigenes Muster“. Ein eigenes Muster aus Version 1.0 bleibt erhalten,
die Synth-Zeilen sind dann einfach leer.

**Menü Ansicht:** Schlagzeug / Pads / Sequencer, Vollbild ein/aus (F11),
16 Farben oder Echtfarben (RGB).

**Menü Klang:** Lautstärke (30/50/75/100 %) und Ausgabe über die
*Soundkarte (echte Klänge)* oder *FM-Synthesizer / PC-Lautsprecher*.

**Tastatur:** `Q` Crash, `W` Ride, `E` Tom hoch, `R` Tom tief,
`A` Hi-Hat, `S` Standtom, `D` Snare, `F` Bass Drum. Leertaste oder
Eingabe Start/Stopp, `1`/`2`/`3` Ansicht, `+`/`-` und Pfeile Tempo ±1,
Bild auf/ab ±10, `L` Muster löschen, `ESC` Sequencer stoppen,
`F1` Hilfe zur Ansicht, `F11` Vollbild. Instrumente und Aktionen wirken
nur beim ersten Tastendruck, nicht bei Tastenwiederholung.

Ansicht, Tempo, Rhythmus, eigenes Muster, Lautstärke, Ausgabe und
Farben stehen beim nächsten Start wieder da (GEOS.INI, Abschnitt
`[GeoDrum]`).

## Klang und seine Grenzen

- Zwölf eigene, synthetisch erzeugte Klänge als 8-Bit-PCM (11025 Hz,
  zusammen 56.225 Byte) in sieben Ressourcen (`SoundTief` bis
  `SoundSynth3`), erzeugt von `tools/gen_data.py`; zum Anhören als
  WAV in `tools/klaenge/`. Keine fremden Samples. Die vier
  Synth-Klänge liegen in Grundtonlage vor; der Mischer bringt sie per
  Abspielgeschwindigkeit auf die Melodietonne des Schritts.
- Weil die Soundkarte sonst nur nacheinander spielt, mischt GeoDrum
  selbst: ein Software-Mischer mit 16 Stimmen spielt Muster und
  Live-Anschläge gleichzeitig. Dasselbe Schlagzeug-Instrument startet
  seine Stimme neu, Synth-Spuren dürfen überlappen (Fläche), bei
  Überlastung wird die älteste Stimme übernommen. Eine weiche
  Begrenzung verhindert hartes Verzerren (kein Clipping).
- Der Mischer arbeitet mit einem kleinen Vorlauf (rund 50 ms plus
  Treiberpuffer). Live-Anschläge kommen deshalb minimal verzögert;
  das ist der Preis für gleichzeitige Stimmen.
- Ohne Soundkarte mit Sample-Wiedergabe spielt der FM-Synthesizer echte
  General-MIDI-Klänge, auch die Synth-Spuren (Synth-Bass, Lead,
  Square-Arpeggio, Warm-Pad) mit ihren Melodietönen. Auf dem reinen PC-Lautsprecher ist
  unter Umständen nur eine Stimme möglich – die Klänge kommen dann
  nacheinander statt gleichzeitig und sind deutlich einfacher.

## Technik

- **Genaues Tempo:** gezählt wird mit `TimerGetCount()` (60 Ticks/s)
  und einem Rest-Akkumulator (3600 Einheiten = ein Sechzehntel-Schritt).
  Der Host-Test weist nach: 120 BPM ergeben 480 Schritte in 60 s,
  97 BPM läuft nicht weg.
- **Zwei Threads:** Die Oberfläche (UI-Thread) zeichnet und zählt die
  Schritte; der Prozess-Thread besitzt die Klang-Hardware und mischt.
- **Kein Holpern (1.1):** In 1.0 wurde bei jedem Anschlag, jedem
  Schritt und jedem Leucht-Tick (60-mal je Sekunde) die ganze Szene
  neu in die HugeBitmap gemalt und das ganze Fenster ausgegeben – auf
  echter Hardware dauerte das länger als ein Schritt. Jetzt steht die
  ruhende Szene einmal in der HugeBitmap (Cache, wie beim Metronom
  1.1) und wird nur bei Ansicht, Größe, Farben oder Muster neu
  gemalt. Anschlag-Leuchten und laufender Schritt sind kleine
  Überlagerungen; beim Ausklingen wird nur der betroffene Ausschnitt
  aus dem Cache wiederhergestellt (Dirty-Rect). Klänge werden immer
  vor dem Zeichnen bestellt. Maximiert sind das je Schritt rund
  4 % der Fensterfläche statt 100 %, je Anschlag gar kein Blit und
  beim Ausklingen 8–25 %. Format `BMF_4BIT` bei 16 Farben,
  `BMF_24BIT` bei Echtfarben; schlägt das Anlegen fehl, wird direkt
  gezeichnet.
- **Systemschriften (1.1):** Beschriftungen in Berkeley (Fußzeile),
  Bison (Instrumentennamen, Zahlen), Esquire (Reiter, Pad-Namen) und
  University (Schriftzug auf der Bass Drum, Programmname), eingefärbt
  wie bisher. Wunschgrößen werden auf vorhandene Bitmap-Größen
  gerundet, damit nichts skaliert werden muss.
- **Eine Geometrie für Bild und Maus:** Reiter, Drumset, Pads und
  Raster werden aus denselben proportionalen Maßen (`glogic.goh`)
  gezeichnet und getroffen, damit Bild und Klickfläche nie
  auseinanderlaufen.
- „Info über GeoDrum“ im Menü Datei mit Möllerjaner-Logo; ESC schließt
  den Dialog. Die Hilfe ist eine eigene FreeGEOS-Hilfe „GeoDrum Hilfe“,
  Vorschlag in `hilfe/HILFE-VORSCHLAG.TXT`.
- Programmsymbol (rotes Schlagzeug auf durchsichtigem Grund) in allen
  Größen 64×40, 48×30, 32×20 und 15×15 (Mini-Symbol für die
  Listenansicht), erzeugt von `tools/make_icon.py`; das große Symbol
  liegt als `icon/geodrum-64x40.pcx` für den Icon-Editor bereit.
- Quelltext in ASCII-Schreibweise (Umlaute als Oktalwerte in C-Strings,
  ae/oe/ue in Kommentaren), ausführlich und verständlich kommentiert.

## Getestet

- **Host-Test** (`test/`): 4758 Prüfungen, 0 Fehler – Muster mit
  Schlagzeug- und Synth-Spuren, Rhythmen, Schrittmasken,
  Anschlagstärken, Synth-Melodien und Tonhöhen, Migration alter
  Muster aus 1.0, Tempo-Genauigkeit, Schriftgrößen, Dirty-Rect-
  Ausschnitte und die Geometrie (Reiter, Instrumente, Pads, alle
  192 Rasterzellen) bei vier Fenstergrößen von klein bis maximiert.
- **Echter Lauf in FreeGEOS unter Basebox** (16. Dezember 2026), normale
  und EC-Fassung: kleines Startfenster, maximiert/Vollbild (F11), alle
  drei Ansichten mit Systemschriften, jedes der acht Instrumente per
  Maus und Tastatur, Techno mit Synth-Spuren bei 200 BPM abspielen und
  dazu spielen, Schritte ändern („Eigenes Muster“), Löschen, Tempo per
  Tasten ändern, 16 Farben und Echtfarben, FM-Ausgabe, Info-Dialog
  (Version 1.1) mit ESC, Schließen und Wiederöffnen mit erhaltenem
  eigenem Muster samt Synth-Schritten, Migration eines 1.0-Musters
  (Schlagzeug bleibt, Synth-Zeilen leer).
- **Ton aufgenommen und ausgewertet** (Basebox-Audioaufnahme): Techno
  bei 200 BPM mit Synth-Bass/Pluck/Arpeggio/Pad, Pegel gesund
  (Spitze 0,63), kein Clipping; FM-Ausgabe klingt, in der
  Testumgebung aber leiser als die Soundkarte. Die Schrittfolge in
  der Aufnahme ist in dieser Testumgebung nur eingeschränkt
  aussagekräftig, weil parallel eine zweite Basebox-Instanz die CPU
  teilte; die Tempo-Rechnung selbst ist im Host-Test nachgewiesen.
- Beide Fassungen bauen ohne Compiler-Warnungen. Der Glue meldet nur die
  allgemeine Empfehlung, Fixed-Speicher in bewegliche Ressourcen zu
  verlagern (Fixed-Größe 1712 Byte).

Noch nicht geprüft ist GeoDrum 1.1 auf echter Hardware: Ob es dort
jetzt flüssig läuft (das war der Anlass für 1.1), Klang und Latenz auf
der jeweiligen Soundkarte, Farben und Symbol auf dem Zielsystem und das
allgemeine Spielgefühl kann nur der Test dort bestätigen.

## Bauen

Mit dem FreeGEOS-SDK aus
[bluewaysw/pcgeos](https://github.com/bluewaysw/pcgeos):

```
copy GeoDrum %LOCAL_ROOT%\Appl\GeoDrum
cd %LOCAL_ROOT%\Appl\GeoDrum
mkmf
pmake depend
pmake                (geodrumec.geo)
pmake geodrum.geo    (normale Version)
```

## Prüfstand

```
cd test
gcc -Wall -Wextra -o harness main.c && ./harness
```

2026 © Johannes Möller, Syhra – Apache-Lizenz 2.0
