# 45 level-90 bots for nine finder parties (item 1234 soak; the item 1219 cohere roster widened): Protection Warrior 73
# tanks, Holy Paladin 65 healers, Frost Mage 64 damage, created tanks first, then healers, then mages (guid order seats
# the pool: 9 tank slots, 9 healer slots, 27 damage).
TANKS="Cotanka Cotankb Cotankc Cotankd Cotanke Cotankf Cotankg Cotankh Cotanki"
HEALS="Coheala Cohealb Cohealc Coheald Coheale Cohealf Cohealg Cohealh Coheali"
MAGES=""
for a in a b c d e f g h i; do for b in a b c; do MAGES="$MAGES Comag$a$b"; done; done
MAGES=$(echo $MAGES)
ALL="$TANKS $HEALS $MAGES"
