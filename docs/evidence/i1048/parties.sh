# One level-90 party per run (item 1048): tank (Protection Warrior 73), healer (Discipline Priest 256), 3 damage (Frost Mage 64).
# A killed boss locks the party's bots to that instance, so each boss pull uses a new prefix (P=Ha, P=Na ...).
P=${P:-Ha}
PARTIES=("${P}tank ${P}heal ${P}magea ${P}mageb ${P}magec")
TANKS="${P}tank"; HEALS="${P}heal"; MAGES="${P}magea ${P}mageb ${P}magec"
ALL="${P}tank ${P}heal ${P}magea ${P}mageb ${P}magec"
