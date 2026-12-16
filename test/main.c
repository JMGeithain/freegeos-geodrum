/* Pruefstand fuer GeoDrum 1.1: uebersetzt die reine Logik
 * (GeoDrum/glogic.goh) mit gcc und prueft Muster mit
 * Schlagzeug- und Synthesizer-Spuren, fertige Rhythmen,
 * Melodien und Tonhoehen, die Migration alter Muster aus
 * 1.0, Tempo-Rechnung, Schriftgroessen der Systemschriften,
 * die Ausschnitte fuer sparsames Neuzeichnen und die
 * Trefferzonen aller drei Ansichten bei kleiner und
 * grosser Fensterflaeche.
 *
 * Bauen und laufen lassen:
 *   gcc -Wall -o harness main.c && ./harness
 * Rueckgabe 0 = alles gut, sonst Zahl der Fehler. */
#include <stdio.h>
#include <string.h>

/* GEOS-Typen, wie sie glogic.goh erwartet */
typedef unsigned short word;
typedef unsigned char byte;
typedef short sword;
typedef long sdword;
typedef unsigned long dword;
typedef int Boolean;
#define TRUE 1
#define FALSE 0

#include "../GeoDrum/glogic.goh"

static int fails, checks;

#define CHECK(cond, msg) do { \
    checks++; \
    if (!(cond)) { printf("FEHLER: %s (Zeile %d)\n", msg, __LINE__); fails++; } \
} while (0)

int main(void)
{
    word pattern[NTRACK];
    word p, i, s;
    dword acc;
    sword cx, cy, rx, ry;
    byte vel;
    word instr, step;
    /* Fensterflaechen: klein (Start) und gross (maximiert) */
    static const sword sizes[4][2] = { { 470, 300 }, { 630, 390 }, { 340, 230 }, { 800, 560 } };
    int si;

    /* --- Fertige Rhythmen: Form und Inhalt --- */
    for (p = 0; p < NPRESET; p++) {
        for (i = 0; i < NTRACK; i++) {
            CHECK(strlen(presetRows[p][i]) == NSTEPS,
                  "Rhythmus-Zeile hat 16 Zeichen");
        }
        CHECK(presetTempo[p] >= TEMPO_MIN && presetTempo[p] <= TEMPO_MAX,
              "Rhythmus-Tempo im Bereich");
        PatternLoadPreset(pattern, p);
        /* Jeder Rhythmus hat Bass und Snare, sonst waere er leer */
        CHECK(pattern[IN_BASS] != 0, "Rhythmus hat Bass Drum");
        CHECK(pattern[IN_SNARE] != 0, "Rhythmus hat Snare");
        /* Schrittmaske stimmt mit den Zeilen ueberein */
        for (s = 0; s < NSTEPS; s++) {
            word mask = PatternStepMask(pattern, s);
            for (i = 0; i < NTRACK; i++) {
                int want = presetRows[p][i][s] == 'x';
                int got = (mask & (1 << i)) != 0;
                CHECK(want == got, "Schrittmaske wie Rhythmus-Zeile");
            }
        }
    }
    /* Rock: Snare auf 4 und 12, Crash auf der Eins */
    PatternLoadPreset(pattern, 0);
    CHECK(pattern[IN_SNARE] == ((1 << 4) | (1 << 12)), "Rock-Snare auf 4/12");
    CHECK(pattern[IN_CRASH] == 1, "Rock-Crash auf der Eins");
    /* Techno: Bass auf jedem Viertel */
    PatternLoadPreset(pattern, 3);
    CHECK(pattern[IN_BASS] == ((1 << 0) | (1 << 4) | (1 << 8) | (1 << 12)),
          "Techno-Bass vier auf dem Boden");
    /* Synth-Spuren in den Rhythmen: Techno/Disco/Pop haben
     * Synth-Bass und Arpeggio, Ballade Flaeche und Pluck,
     * jeder Rhythmus mindestens eine Synth-Spur. */
    for (p = 0; p < NPRESET; p++) {
        PatternLoadPreset(pattern, p);
        CHECK(pattern[IN_SYNBASS] || pattern[IN_SYNPLUCK] ||
              pattern[IN_SYNARP] || pattern[IN_SYNPAD],
              "Rhythmus hat Synth-Spur");
    }
    PatternLoadPreset(pattern, 3);      /* Techno */
    CHECK(pattern[IN_SYNARP] != 0 && pattern[IN_SYNBASS] != 0,
          "Techno mit Arpeggio und Synth-Bass");
    PatternLoadPreset(pattern, 5);      /* Ballade */
    CHECK(pattern[IN_SYNPAD] != 0 && pattern[IN_SYNPLUCK] != 0,
          "Ballade mit Pad und Pluck");
    /* Schrittmaske enthaelt Synth-Bits (Bit 8..11) */
    PatternClear(pattern);
    PatternSet(pattern, IN_SYNARP, 5, TRUE);
    CHECK(PatternStepMask(pattern, 5) == (1 << IN_SYNARP),
          "Synth-Bit in Schrittmaske");
    CHECK(PatternToggle(pattern, IN_SYNPAD, 0) == TRUE,
          "Synth-Schritt umschalten");
    CHECK(PatternToggle(pattern, NTRACK, 0) == FALSE,
          "Spur ausserhalb (12)");

    /* --- Muster aendern --- */
    PatternClear(pattern);
    CHECK(PatternStepMask(pattern, 0) == 0, "geloeschtes Muster ist leer");
    CHECK(PatternToggle(pattern, IN_BASS, 0) == TRUE, "Umschalten an");
    CHECK(PatternToggle(pattern, IN_BASS, 0) == FALSE, "Umschalten aus");
    PatternSet(pattern, IN_SNARE, 4, TRUE);
    PatternSet(pattern, IN_SNARE, 4, TRUE);
    CHECK(pattern[IN_SNARE] == (1 << 4), "Setzen ist wiederholbar");
    PatternSet(pattern, IN_SNARE, 4, FALSE);
    CHECK(pattern[IN_SNARE] == 0, "Setzen aus");
    CHECK(PatternToggle(pattern, NINSTR, 0) == TRUE,
          "erste Synth-Spur ist gueltig");
    CHECK(PatternToggle(pattern, 0, NSTEPS) == FALSE, "Schritt ausserhalb");
    CHECK(PatternLoadPreset(pattern, 99) == 120, "ungueltiger Rhythmus");
    CHECK(PatternStepMask(pattern, NSTEPS) == 0, "Schritt ausserhalb leer");

    /* --- Anschlagstaerke --- */
    for (i = 0; i < NTRACK; i++) {
        for (s = 0; s < NSTEPS; s++) {
            byte v = VelForStep(i, s);
            CHECK(v >= 1 && v <= 127, "Anschlagstaerke 1..127");
        }
    }
    CHECK(VelForStep(IN_HIHAT, 1) < VelForStep(IN_HIHAT, 2),
          "Hi-Hat zwischen Achteln leiser");
    CHECK(VelForStep(IN_BASS, 0) > VelForStep(IN_BASS, 2),
          "Viertel kraeftiger");

    /* --- Synthesizer-Melodien und Tonhoehen --- */
    for (i = IN_SYNBASS; i < NTRACK; i++) {
        for (s = 0; s < NSTEPS; s++) {
            word note = SynthNote(i, s);
            word rate = NoteRate256(note, synthBaseNote[i - IN_SYNBASS]);
            CHECK(note >= 29 && note <= 84, "Synth-Ton im Bereich");
            /* Geschwindigkeit plausibel: Viertel bis Vierfach */
            CHECK(rate >= 64 && rate <= 1024, "Synth-Rate plausibel");
            CHECK(NoteFreqHz(note) >= 40 && NoteFreqHz(note) <= 1200,
                  "Synth-Frequenz plausibel");
        }
    }
    CHECK(SynthNote(IN_BASS, 0) == 0, "Schlagzeug hat keine Melodie");
    CHECK(SynthNote(IN_SYNBASS, NSTEPS) == 0, "Schritt ausserhalb");
    /* Grundton = Originalgeschwindigkeit, Oktave = doppelt,
     * Halbton hoeher = schneller, tiefer = langsamer. */
    CHECK(NoteRate256(69, 69) == 256, "Grundton Rate 256");
    CHECK(NoteRate256(81, 69) == 512, "Oktave Rate 512");
    CHECK(NoteRate256(57, 69) == 128, "Oktave tiefer Rate 128");
    CHECK(NoteRate256(70, 69) > 256, "Halbton hoeher schneller");
    CHECK(NoteRate256(68, 69) < 256, "Halbton tiefer langsamer");
    CHECK(NoteRate256(45, 45) == 256, "Bass-Grundton Rate 256");
    /* Arpeggio steigt je Akkordviertel auf */
    for (s = 0; s < NSTEPS; s += 4) {
        CHECK(SynthNote(IN_SYNARP, s) < SynthNote(IN_SYNARP, s + 3),
              "Arpeggio steigt auf");
    }
    /* Pad haelt je Viertel einen Ton */
    for (s = 0; s < NSTEPS; s += 4) {
        CHECK(SynthNote(IN_SYNPAD, s) == SynthNote(IN_SYNPAD, s + 3),
              "Pad-Ton je Akkord gleich");
    }
    CHECK(NoteFreqHz(69) == 440, "A4 = 440 Hz");
    CHECK(NoteFreqHz(0) == NoteFreqHz(24), "Frequenz unten begrenzt");
    CHECK(NoteFreqHz(200) == NoteFreqHz(84), "Frequenz oben begrenzt");

    /* --- Migration: altes Muster aus 1.0 (nur Muster0..7) --- */
    {
        word saved[NTRACK];
        word present;
        for (i = 0; i < NTRACK; i++) saved[i] = (word) (0x1111 * (i + 1));
        present = 0xFF;                 /* nur Schlagzeug-Schluessel */
        PatternLoadSaved(pattern, saved, present);
        for (i = 0; i < NINSTR; i++)
            CHECK(pattern[i] == saved[i], "altes Muster bleibt");
        for (i = NINSTR; i < NTRACK; i++)
            CHECK(pattern[i] == 0, "Synth-Spur leer statt Zufall");
        present = 0xFFF;                /* alle Schluessel (1.1) */
        PatternLoadSaved(pattern, saved, present);
        for (i = 0; i < NTRACK; i++)
            CHECK(pattern[i] == saved[i], "neues Muster komplett");
        PatternLoadSaved(pattern, saved, 0);
        for (i = 0; i < NTRACK; i++)
            CHECK(pattern[i] == 0, "ohne Schluessel leeres Muster");
    }

    /* --- Systemschriften: nur vorhandene Groessen --- */
    {
        static const byte want[4][6] = {
            { 9, 10, 12, 14, 18, 18 }, { 9, 10, 12, 14, 18, 18 },
            { 9, 12, 14, 14, 14, 14 }, { 9, 10, 12, 14, 18, 24 }
        };
        word role, w;
        for (role = 0; role < 4; role++) {
            for (w = 6; w <= 30; w++) {
                word got = SnapFontSize(role, w);
                int ok = 0, k;
                for (k = 0; k < 6; k++) if (got == want[role][k]) ok = 1;
                CHECK(ok, "Schriftgroesse existiert wirklich");
            }
        }
        CHECK(SnapFontSize(FONTROLE_NUMBER, 10) == 9 ||
              SnapFontSize(FONTROLE_NUMBER, 10) == 12,
              "Bison kennt keine 10");
        CHECK(SnapFontSize(FONTROLE_TITLE, 24) == 24,
              "University gross fuer Schriftzug");
        CHECK(SnapFontSize(FONTROLE_TEXT, 9) == 9, "Berkeley klein");
    }

    /* --- Tempo --- */
    CHECK(ClampTempo(10) == TEMPO_MIN, "Tempo unten begrenzt");
    CHECK(ClampTempo(999) == TEMPO_MAX, "Tempo oben begrenzt");
    CHECK(ClampTempo(120) == 120, "Tempo unveraendert");
    /* 120 BPM = 8 Schritte je Sekunde: in 3600 Ticks (60 s)
     * muessen genau 480 Schritte fallen, ohne Weglaufen. */
    acc = 0;
    {
        dword total = 0, tick;
        for (tick = 0; tick < 3600; tick++) total += TempoAdvance(&acc, 1, 120);
        CHECK(total == 480, "120 BPM: 480 Schritte in 60 s");
    }
    /* 97 BPM, krumme Tick-Abstaende (Bild braucht mal laenger):
     * 97*4 = 388 Schritte je Minute, Toleranz 1. */
    acc = 0;
    {
        dword total = 0, t = 0;
        static const dword dts[4] = { 1, 2, 1, 3 };
        int k = 0;
        while (t < 3600) {
            dword dt = dts[k++ & 3];
            if (t + dt > 3600) dt = 3600 - t;
            total += TempoAdvance(&acc, dt, 97);
            t += dt;
        }
        CHECK(total >= 387 && total <= 389, "97 BPM ohne Weglaufen");
    }
    /* Schnellstes Tempo: 200 BPM = 13,3 Schritte/s, Schritt alle
     * 4-5 Ticks - nie zwei Schritte in einem Tick. */
    acc = 0;
    {
        dword tick;
        for (tick = 0; tick < 600; tick++)
            CHECK(TempoAdvance(&acc, 1, TEMPO_MAX) <= 1,
                  "200 BPM: hoechstens ein Schritt je Tick");
    }

    /* --- Geometrie bei drei Fensterflaechen --- */
    for (si = 0; si < 4; si++) {
        sword W = sizes[si][0], H = sizes[si][1];
        /* Reiter: Mitte jedes Reiters trifft, rechts daneben nicht */
        for (i = 0; i < 3; i++) {
            sword l, t, r, b;
            TabRect(i, W, H, &l, &t, &r, &b);
            CHECK(TabAt((l + r) / 2, (t + b) / 2, W, H) == (sword) i,
                  "Reiter-Mitte trifft");
        }
        CHECK(TabAt(W - 5, TabH(H) / 2, W, H) == -1, "neben Reitern kein Treffer");
        /* Reiter wachsen mit: bei 800 Punkten Breite ist der
         * dritte Reiter weit rechts (16-Bit-Ueberlauf-Falle) */
        {
            sword l, t, r, b;
            TabRect(2, W, H, &l, &t, &r, &b);
            CHECK(r - l > W / 8, "Reiter proportional breit");
            CHECK(l > W / 4, "dritter Reiter rechts");
        }
        CHECK(TabAt(W / 2, H - 2, W, H) == -1, "unten kein Reiter");

        /* Schlagzeug: Mittelpunkt jedes Instruments trifft es selbst
         * (ausser wo ein vorderes Instrument darueberliegt: dann
         * muss es eines der vorderen sein, nie -1). */
        for (i = 0; i < NINSTR; i++) {
            sword hit;
            KitGeom(i, W, H, &cx, &cy, &rx, &ry);
            CHECK(cx - rx >= -4 && cx + rx <= W + 4, "Instrument in der Breite");
            CHECK(cy - ry >= ContentTop(H) - 4 && cy + ry <= H - HintH(H) + 4,
                  "Instrument in der Inhaltshoehe");
            hit = KitHit(cx, cy, W, H);
            CHECK(hit >= 0, "Instrumenten-Mitte trifft etwas");
            if (i == IN_CRASH || i == IN_RIDE || i == IN_HIHAT ||
                i == IN_SNARE || i == IN_STAND)
                CHECK(hit == (sword) i, "freie Instrumenten-Mitte trifft sich selbst");
        }
        CHECK(KitHit(2, ContentTop(H) + 2, W, H) == -1, "Ecke oben links leer");
        /* Bass Drum unten Mitte, aber nicht die Snare davor */
        KitGeom(IN_BASS, W, H, &cx, &cy, &rx, &ry);
        CHECK(KitHit(cx, cy + ry / 2, W, H) == IN_BASS, "Bass Drum unten trifft Bass");

        /* Pads: Mitte jedes Pads, Anschlagstaerke unten groesser */
        for (i = 0; i < NINSTR; i++) {
            sword l, t, r, b;
            byte vTop, vBot;
            PadRect(i, W, H, &l, &t, &r, &b);
            CHECK(r > l + 30 && b > t + 20, "Pad gross genug");
            CHECK(PadHit((l + r) / 2, (t + b) / 2, W, H, &vel) == (sword) i,
                  "Pad-Mitte trifft");
            PadHit((l + r) / 2, t + 2, W, H, &vTop);
            PadHit((l + r) / 2, b - 3, W, H, &vBot);
            CHECK(vBot > vTop, "Pad unten kraeftiger als oben");
            CHECK(vTop >= 40 && vBot <= 127, "Pad-Anschlag im Bereich");
        }
        CHECK(PadHit(W / 2, ContentTop(H) + 2, W, H, &vel) == -1,
              "Schritt-Anzeige ist kein Pad");

        /* Sequencer: Mitte jeder Zelle trifft Zeile und Schritt */
        {
            sword x0, y0, cw, chh, row;
            SeqGrid(W, H, &x0, &y0, &cw, &chh);
            CHECK(cw >= 8 && chh >= 10, "Zellen gross genug");
            CHECK(SeqCellX(x0, cw, 15) + cw <= W, "Raster passt in die Breite");
            CHECK(y0 + NTRACK * chh <= H - HintH(H) + chh,
                  "12 Zeilen passen in die Hoehe");
            for (row = 0; row < NTRACK; row++) {
                for (s = 0; s < NSTEPS; s++) {
                    sword x = SeqCellX(x0, cw, s) + cw / 2;
                    sword y = y0 + row * chh + chh / 2;
                    CHECK(SeqCellAt(x, y, W, H, &instr, &step),
                          "Zellen-Mitte trifft");
                    CHECK(instr == seqRowInstr[row] && step == s,
                          "Zelle ist richtige Zeile/Schritt");
                }
            }
            CHECK(!SeqCellAt(4, y0 + chh / 2, W, H, &instr, &step),
                  "Beschriftung links trifft keine Zelle");
            CHECK(!SeqCellAt(W - 2, H - 2, W, H, &instr, &step),
                  "Statuszeile trifft keine Zelle");
        }
    }

    /* --- Ausschnitte fuer sparsames Neuzeichnen (1.1) --- */
    for (si = 0; si < 4; si++) {
        sword W = sizes[si][0], H = sizes[si][1];
        sword l, t, r, b, l2, t2, r2, b2;
        /* Instrumenten-Ausschnitt enthaelt das Instrument und
         * bleibt in der Flaeche, ist aber viel kleiner als sie
         * (das ist der ganze Punkt gegen das Holpern). */
        for (i = 0; i < NINSTR; i++) {
            KitFlashRect(i, W, H, &l, &t, &r, &b);
            KitGeom(i, W, H, &cx, &cy, &rx, &ry);
            CHECK(l <= cx - rx && r >= cx + rx, "Ausschnitt deckt Instrument");
            CHECK(l >= 0 && r <= W && t >= ContentTop(H) &&
                  b <= H - HintH(H), "Ausschnitt in der Flaeche");
            CHECK((sdword) (r - l) * (b - t) <
                  (sdword) W * H / 2, "Ausschnitt kleiner als halbe Flaeche");
        }
        /* Schritt-Spalten: decken alle 12 Zeilen, schmal,
         * benachbarte Spalten ueberlappen nicht wesentlich */
        for (s = 0; s < NSTEPS; s++) {
            sword x0, y0, cw, chh;
            SeqGrid(W, H, &x0, &y0, &cw, &chh);
            SeqColRect(s, W, H, &l, &t, &r, &b);
            CHECK(l <= SeqCellX(x0, cw, s) &&
                  r >= SeqCellX(x0, cw, s) + cw - 1,
                  "Spalten-Ausschnitt deckt Zelle");
            CHECK(b >= y0 + NTRACK * chh - 1 || b == H - HintH(H),
                  "Spalten-Ausschnitt deckt Zeilen");
            CHECK(r - l <= cw + 4, "Spalten-Ausschnitt schmal");
            CHECK(t == ContentTop(H), "Spalten-Ausschnitt ab Nummer");
        }
        SeqColRect(0, W, H, &l, &t, &r, &b);
        SeqColRect(1, W, H, &l2, &t2, &r2, &b2);
        CHECK(!RectsOverlap(l, t, r - 2, b, l2 + 2, t2, r2, b2),
              "Nachbarspalten getrennt");
        CHECK(RectsOverlap(l, t, r, b, l, t, r, b),
              "Rechteck ueberlappt sich selbst");
        CHECK(!RectsOverlap(0, 0, 10, 10, 20, 20, 30, 30),
              "Getrennte Rechtecke");
        /* Zellen-Ausschnitt deckt die Zelle jeder Spur */
        for (i = 0; i < NTRACK; i++) {
            SeqCellRect(i, 7, W, H, &l, &t, &r, &b);
            CHECK(r > l && b > t, "Zellen-Ausschnitt nicht leer");
            CHECK(l >= SeqLabelW(W), "Zellen-Ausschnitt im Raster");
        }
        /* Schritt-Punkte-Ausschnitt: schmale Reihe oben */
        StepDotsRect(W, H, &l, &t, &r, &b);
        CHECK(t == ContentTop(H) && b - t <= 32, "Punkte-Reihe schmal");
        CHECK(l >= 0 && r <= W, "Punkte-Reihe in der Breite");
        /* Beschriftungs-Ausschnitt links, deckt 12 Zeilen */
        SeqLabelRect(W, H, &l, &t, &r, &b);
        CHECK(l == 0 && r > 60, "Beschriftungen links");
        CHECK(b - t >= 12 * 10, "Beschriftungen 12 Zeilen hoch");
    }

    /* Tasten: alle verschieden */
    for (i = 0; i < NINSTR; i++) {
        word j;
        for (j = i + 1; j < NINSTR; j++)
            CHECK(instrKey[i] != instrKey[j], "Tasten verschieden");
    }

    printf("%d Pruefungen, %d Fehler\n", checks, fails);
    return fails ? 1 : 0;
}
