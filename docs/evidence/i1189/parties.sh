# Item 1189: nine finder parties at once (item 1235's 9-party recipe), healers Mistweaver Monk 270.
# Created tanks, then healers, then mages, so guid order seats the pool with each class in its role.
TANKS="Mwtanka Mwtankb Mwtankc Mwtankd Mwtanke Mwtankf Mwtankg Mwtankh Mwtanki"
HEALS="Mwheala Mwhealb Mwhealc Mwheald Mwheale Mwhealf Mwhealg Mwhealh Mwheali"
MAGES="$(for a in a b c; do for b in a b c d e f g h i; do printf 'Mwm%s%s ' $a $b; done; done)"
ALL="$TANKS $HEALS $MAGES"
