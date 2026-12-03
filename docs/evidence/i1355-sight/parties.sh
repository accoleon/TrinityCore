# Three parties. a, b: Protection Warrior tank, Discipline Priest healer, 3 Frost Mages.
# c: Protection Warrior tank, Holy Paladin healer, 3 Frost Mages.
# PFX picks the run's name set: S (default).
P=${PFX:-S}
TANKS="${P}atank ${P}btank ${P}ctank"; PRIESTS="${P}aheal ${P}bheal"; PALS="${P}cheal"; HEALS="$PRIESTS $PALS"
MAGES="${P}amagea ${P}amageb ${P}amagec ${P}bmagea ${P}bmageb ${P}bmagec ${P}cmagea ${P}cmageb ${P}cmagec"
ALL="$TANKS $HEALS $MAGES"
