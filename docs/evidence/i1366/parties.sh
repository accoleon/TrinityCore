# Item 1366: four parties (letters e, g, d, b), Protection Warrior tank, one healer spec each, 3 Frost Mage.
# Healers: a Holy Paladin 65, b Restoration Druid 105, c Discipline Priest 256, d Holy Priest 257,
# e Restoration Shaman 264, f Mistweaver Monk 270, g Preservation Evoker 1468.
L="e g d b"
TANKS=$(for p in $L; do printf 'Q%stank ' $p; done)
HEALS=$(for p in $L; do printf 'Q%sheal ' $p; done)
MAGES=$(for p in $L; do printf 'Q%smagea Q%smageb Q%smagec ' $p $p $p; done)
ALL="$TANKS $HEALS $MAGES"
# name race class spec
HEALDEF="Qeheal 3 7 264
Qgheal 52 13 1468
Qdheal 1 5 257
Qbheal 4 11 105"
