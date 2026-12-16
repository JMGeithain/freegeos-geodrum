#!/usr/bin/env python3
"""Erzeugt die Klaenge von GeoDrum fuer FreeGEOS (Version 1.1).

GeoDrum/gsound.goh  zwoelf Klaenge als 8-Bit-PCM (11025 Hz, vorzeichenlos),
                    auf sieben Ressourcen verteilt (kleine Bloecke fuer den Heap)
tools/klaenge/*.wav dieselben Klaenge zum Anhoeren

Alle Klaenge sind synthetisiert (keine Samples von aussen):
  Bass Drum   Sinus mit Tonhoehenabfall 150 -> 45 Hz plus Anschlag-Klick
  Snare       Rauschen (Teppich) plus 190-Hz-Kesselton
  Hi-Hat      hochpassgefiltertes Rauschen, sehr kurz
  Crash       hochpassgefiltertes Rauschen plus Metall-Teiltoene, lang
  Ride        Metall-Teiltoene (Ping) plus wenig Rauschen
  Toms        Sinus mit Tonhoehenabfall, drei Groessen
  Synth-Bass  Saegezahn mit Obertoenen, tiefpassgefiltert (Grundton A2)
  Synth-Pluck Dreieck mit Obertoenen, kurzes Abklingen (Grundton A4)
  Arpeggio    Rechteck-Teiltoene, kurz (Grundton A4)
  Synth-Pad   verstimmte Saegezaehne Grundton+Quinte+Oktave,
              langsames Einschwingen (Grundton A3)
Die vier Synthesizer-Klaenge werden im Mischer per Abtast-
geschwindigkeit auf die Melodietonne des Schritts gebracht
(siehe SynthNote/NoteRate256 in glogic.goh), darum genuegt
je ein Klang in Grundtonlage.
Aufruf:  python3 gen_data.py
"""
import math, os, random, wave

here = os.path.dirname(os.path.abspath(__file__))
out = os.path.join(here, '..', 'GeoDrum')
RATE = 11025


def env(t, tau, att=0.001):
    """Exponentielles Abklingen mit kurzer Einschwingzeit."""
    return min(1.0, t / att) * math.exp(-t / tau)


def noise_seq(n, seed):
    rnd = random.Random(seed)
    return [rnd.random() * 2 - 1 for _ in range(n)]


def highpass(s, a=0.92):
    """Einfacher Hochpass (Differenz mit Rueckkopplung): nimmt dem
    Rauschen die tiefen Anteile, uebrig bleibt das Zischen der Becken."""
    out, prev_x, prev_y = [], 0.0, 0.0
    for x in s:
        y = a * (prev_y + x - prev_x)
        out.append(y)
        prev_x, prev_y = x, y
    return out


def lowpass(s, a=0.35):
    out, y = [], 0.0
    for x in s:
        y += a * (x - y)
        out.append(y)
    return out


def drum_tone(n_sec, f0, f1, tau, click=0.0, seed=1):
    """Kesselton: Sinus, dessen Tonhoehe von f0 auf f1 abfaellt
    (so klingt ein Fell nach dem Anschlag), dazu optional ein
    kurzer Rausch-Klick als Anschlag."""
    n = int(n_sec * RATE)
    nz = noise_seq(n, seed)
    s, phase = [], 0.0
    for i in range(n):
        t = i / RATE
        f = f1 + (f0 - f1) * math.exp(-t / 0.03)
        phase += 2 * math.pi * f / RATE
        v = math.sin(phase) * env(t, tau, 0.002)
        v += 0.25 * math.sin(2 * phase) * env(t, tau / 2, 0.002)
        if click:
            v += click * nz[i] * env(t, 0.002, 0.0003)
        s.append(v)
    return s


def bass():
    return drum_tone(0.38, 150, 45, 0.11, click=0.7, seed=11)


def snare():
    n = int(0.20 * RATE)
    nz = highpass(noise_seq(n, 22), 0.75)
    s = []
    for i in range(n):
        t = i / RATE
        v = 0.9 * nz[i] * env(t, 0.045, 0.0005)
        v += 0.55 * math.sin(2 * math.pi * 190 * t) * env(t, 0.035, 0.001)
        v += 0.25 * math.sin(2 * math.pi * 330 * t) * env(t, 0.02, 0.001)
        s.append(v)
    return s


def hihat():
    n = int(0.07 * RATE)
    nz = highpass(noise_seq(n, 33), 0.95)
    # Metallischer Anteil: Rechteck-Teiltoene wie bei einer echten Hi-Hat
    s = []
    for i in range(n):
        t = i / RATE
        m = sum(math.sin(2 * math.pi * f * t) for f in (6200, 8400, 10100)) / 3
        s.append((0.8 * nz[i] + 0.35 * m) * env(t, 0.016, 0.0004))
    return s


def crash():
    n = int(0.85 * RATE)
    nz = highpass(noise_seq(n, 44), 0.93)
    s = []
    for i in range(n):
        t = i / RATE
        m = sum(a * math.sin(2 * math.pi * f * t)
                for f, a in ((4100, .30), (5600, .25), (7300, .20), (9500, .12)))
        # erst Anschlag, dann langes Ausklingen
        s.append((0.85 * nz[i] + m) * env(t, 0.24, 0.002))
    return s


def ride():
    n = int(0.70 * RATE)
    nz = highpass(noise_seq(n, 55), 0.94)
    s = []
    for i in range(n):
        t = i / RATE
        m = sum(a * math.sin(2 * math.pi * f * t) * env(t, tau, 0.001)
                for f, a, tau in ((4200, .55, .18), (5800, .35, .12),
                                  (7900, .25, .08), (3100, .20, .25)))
        s.append(m + 0.35 * nz[i] * env(t, 0.10, 0.001))
    return s


def tom(f0, f1, n_sec, tau, seed):
    return drum_tone(n_sec, f0, f1, tau, click=0.35, seed=seed)



def saw(phase):
    """Saegezahn aus der Phase (0..1): steigt linear, springt zurueck."""
    return 2.0 * (phase - math.floor(phase + 0.5))


def synth_bass():
    """Synth-Bass, Grundton A2 (110 Hz): Saegezahn plus Sinus-
    Suboktave, Tiefpass nimmt die Schaerfe, Abklingen wie ein
    gezupfter Bass, aber elektronisch gleichmaessig."""
    n = int(0.40 * RATE)
    raw = []
    for i in range(n):
        t = i / RATE
        v = 0.75 * saw(110 * t) + 0.45 * math.sin(2 * math.pi * 110 * t)
        raw.append(v * env(t, 0.17, 0.003))
    return lowpass(raw, 0.30)


def synth_pluck():
    """Synth-Pluck, Grundton A4 (440 Hz): Dreieck plus wenige
    Obertoene, schnelles Abklingen wie eine gezupfte Saite."""
    n = int(0.32 * RATE)
    s = []
    for i in range(n):
        t = i / RATE
        v = 0.0
        for k, a in ((1, 1.0), (2, 0.35), (3, 0.18), (4, 0.08)):
            v += a * math.sin(2 * math.pi * 440 * k * t)
        s.append(v * env(t, 0.085, 0.002))
    return s


def synth_arp():
    """Arpeggio-Klang, Grundton A4: Rechteck-Teiltoene (nur
    ungerade), kurz und hell, damit schnelle Tonfolgen klar
    bleiben."""
    n = int(0.20 * RATE)
    s = []
    for i in range(n):
        t = i / RATE
        v = 0.0
        for k, a in ((1, 1.0), (3, 0.33), (5, 0.20), (7, 0.12)):
            v += a * math.sin(2 * math.pi * 440 * k * t)
        s.append(v * env(t, 0.055, 0.0015))
    return lowpass(s, 0.55)


def synth_pad():
    """Synth-Pad (Flaeche), Grundton A3 (220 Hz): Grundton,
    Quinte und Oktave als leicht verstimmte Saegezaehne mit
    langsamem Einschwingen und langem Ausklingen."""
    n = int(0.85 * RATE)
    raw = []
    for i in range(n):
        t = i / RATE
        v = (0.55 * saw(220 * t) + 0.40 * saw(220 * 1.003 * t)
             + 0.35 * saw(330 * t) + 0.25 * saw(440 * t))
        raw.append(v * env(t, 0.50, 0.09))
    return lowpass(raw, 0.22)


def pcm(s, vol):
    """Auf 8-Bit-PCM (0..255, Mitte 128) normieren und sanft auslaufen lassen."""
    peak = max(abs(v) for v in s) or 1.0
    d = [max(0, min(255, round(128 + 118 * vol * v / peak))) for v in s]
    fade = min(len(d), int(0.006 * RATE))
    for k in range(fade):
        i = len(d) - fade + k
        d[i] = round(128 + (d[i] - 128) * (fade - k) / fade)
    return d


# Reihenfolge = Instrumenten-Nummern im Programm (siehe glogic.goh)
sounds = {
    'SndBass':    pcm(bass(), 1.0),                    # 0 Bass Drum
    'SndSnare':   pcm(snare(), 0.95),                  # 1 Snare
    'SndHiHat':   pcm(hihat(), 0.70),                  # 2 Hi-Hat
    'SndCrash':   pcm(crash(), 0.90),                  # 3 Crash
    'SndRide':    pcm(ride(), 0.80),                   # 4 Ride
    'SndTomHoch': pcm(tom(210, 130, 0.32, 0.09, 66), 0.95),   # 5 Tom hoch
    'SndTomTief': pcm(tom(165, 100, 0.36, 0.10, 77), 0.95),   # 6 Tom tief
    'SndStand':   pcm(tom(125, 72, 0.45, 0.13, 88), 1.0),     # 7 Standtom
    'SndSynBass': pcm(synth_bass(), 0.95),                    # 8 Synth-Bass
    'SndSynPluck': pcm(synth_pluck(), 0.80),                  # 9 Synth-Pluck
    'SndSynArp':  pcm(synth_arp(), 0.70),                     # 10 Arpeggio
    'SndSynPad':  pcm(synth_pad(), 0.75),                     # 11 Synth-Pad
}

# Je Ressource nur wenige Klaenge, damit die Speicherbloecke klein bleiben
resources = [
    ('SoundTief',  ['SndBass', 'SndStand']),
    ('SoundMitte', ['SndSnare', 'SndTomHoch', 'SndTomTief']),
    ('SoundHoch',  ['SndHiHat', 'SndRide']),
    ('SoundCrash', ['SndCrash']),
    ('SoundSynth1', ['SndSynBass', 'SndSynPluck']),
    ('SoundSynth2', ['SndSynArp']),
    ('SoundSynth3', ['SndSynPad']),
]

total = 0
with open(os.path.join(out, 'gsound.goh'), 'w') as f:
    f.write('/* Erzeugt von tools/gen_data.py - nicht von Hand aendern.\n')
    f.write(' * Zwoelf Klaenge (8 Schlagzeug, 4 Synthesizer), 8-Bit-PCM,\n')
    f.write(' * vorzeichenlos, %d Hz, mono.\n' % RATE)
    f.write(' * Reihenfolge der Instrumente: Bass, Snare, Hi-Hat, Crash, Ride,\n')
    f.write(' * Tom hoch, Tom tief, Standtom, Synth-Bass, Synth-Pluck,\n')
    f.write(' * Arpeggio, Synth-Pad (siehe glogic.goh). */\n\n')
    for res, names in resources:
        f.write('@start %s, data;\n\n' % res)
        for name in names:
            d = sounds[name]
            total += len(d)
            f.write('/* %s: %d Abtastwerte = %.2f s */\n' % (name, len(d), len(d) / RATE))
            f.write('@chunk byte %s[] = {\n' % name)
            for i in range(0, len(d), 16):
                f.write('    ' + ', '.join('0x%02x' % v for v in d[i:i + 16]) + ',\n')
            f.write('};\n\n')
        f.write('@end %s;\n\n' % res)

wd = os.path.join(here, 'klaenge')
os.makedirs(wd, exist_ok=True)
for name, d in sounds.items():
    w = wave.open(os.path.join(wd, name + '.wav'), 'wb')
    w.setnchannels(1); w.setsampwidth(1); w.setframerate(RATE)
    w.writeframes(bytes(d)); w.close()

print('gsound.goh geschrieben (%d Bytes Klang, %.2f s gesamt)' % (total, total / RATE))
for name, d in sounds.items():
    print('  %-10s %6d Bytes  %.2f s' % (name, len(d), len(d) / RATE))
