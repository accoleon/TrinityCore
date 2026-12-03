# Item 1354: seven parties (letters a-g), Protection Warrior tank, one healer spec each, 3 Frost Mage.
# Healers: a Holy Paladin 65, b Restoration Druid 105, c Discipline Priest 256, d Holy Priest 257,
# e Restoration Shaman 264, f Mistweaver Monk 270, g Preservation Evoker 1468.
L="a b c d e f g"
TANKS=$(for p in $L; do printf 'Q%stank ' $p; done)
HEALS=$(for p in $L; do printf 'Q%sheal ' $p; done)
MAGES=$(for p in $L; do printf 'Q%smagea Q%smageb Q%smagec ' $p $p $p; done)
ALL="$TANKS $HEALS $MAGES"
# name race class spec
HEALDEF="Qaheal 1 2 65
Qbheal 4 11 105
Qcheal 1 5 256
Qdheal 1 5 257
Qeheal 3 7 264
Qfheal 1 10 270
Qgheal 52 13 1468"
