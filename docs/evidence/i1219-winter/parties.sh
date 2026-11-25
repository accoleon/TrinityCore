# One level-90 party per run (item 1219 winter): tank (Protection Warrior 73), healer (Holy Paladin 65), 3 damage (Frost Mage 64).
# A killed boss locks the party's bots to that instance, so each run uses a new set of five (Ra, Rb, Rc ...).
P=${P:-Rb}
PARTIES=("${P}tank ${P}heal ${P}magea ${P}mageb ${P}magec")
TANKS="${P}tank"; HEALS="${P}heal"; MAGES="${P}magea ${P}mageb ${P}magec"
ALL="${P}tank ${P}heal ${P}magea ${P}mageb ${P}magec"
