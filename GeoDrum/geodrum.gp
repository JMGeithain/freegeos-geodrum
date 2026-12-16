##############################################################################
#
#  PROJEKT:   GeoDrum 1.1 fuer FreeGEOS
#  DATEI:     geodrum.gp  -  Geode-Parameter fuer den GLUE-Linker
#
##############################################################################

name     geodrum.app
longname "GeoDrum"

# Kennung GDRM mit eigener Hersteller-ID 16506 (Programm und Icon)
# GDRM ist frei: Johannes' andere Apps nutzen METR, KLAV, SYNT,
# NOTS, GTSF, GARF, GBNC, GSND, PFLE, RECH.
tokenchars "GDRM"
tokenid    16506

type   appl, process, single
class  GProcessClass
appobj GApp

heapspace 4000
stack     6000

library geos
library ui
library ansic
library sound

resource AppResource  ui-object
resource Interface    ui-object
# Die Zeichenflaeche laeuft im UI-Thread: Der Prozess-Thread mischt
# die Klaenge (kann kurz blockieren), Bild und Tempo laufen weiter.
resource Content      ui-object
resource ICONRESOURCE ui-object
resource StringsUI    lmem read-only shared
# Zwoelf PCM-Klaenge auf sieben Ressourcen verteilt (kleine Bloecke)
resource SoundTief    lmem read-only shared
resource SoundMitte   lmem read-only shared
resource SoundHoch    lmem read-only shared
resource SoundCrash   lmem read-only shared
resource SoundSynth1  lmem read-only shared
resource SoundSynth2  lmem read-only shared
resource SoundSynth3  lmem read-only shared
resource DrawCode     code read-only shared
resource DrawCode2    code read-only shared
resource SoundCode    code read-only shared

export GContentClass
export GDrumClass
