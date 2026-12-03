# Item 1364: four parties (letters c, d, e, g), Protection Warrior tank, one healer spec each, 3 Frost Mage.
# Healers: c Discipline Priest 256, d Holy Priest 257, e Restoration Shaman 264, g Preservation Evoker 1468.
L="c d e g"
TANKS=$(for p in $L; do printf 'Q%stank ' $p; done)
HEALS=$(for p in $L; do printf 'Q%sheal ' $p; done)
MAGES=$(for p in $L; do printf 'Q%smagea Q%smageb Q%smagec ' $p $p $p; done)
ALL="$TANKS $HEALS $MAGES"
# name race class spec
HEALDEF="Qcheal 1 5 256
Qdheal 1 5 257
Qeheal 3 7 264
Qgheal 52 13 1468"
