O=tools/observe/observe; S=slice-paladin662
H(){ $O $S logs --grep 'Hammer of Light 427453 hit' --match count | tail -1 | cut -f1; }
R(){ $O $S console saveall >/dev/null; local s=""; for i in 433674 433732 427441 1246643; do r=$($O $S db "SELECT stackCount FROM character_aura WHERE guid=4 AND spell=$i" | tail -n +2); s="$s a$i=${r:-none}"; done; hp=$($O $S db "SELECT power2 FROM characters WHERE guid=4"|tail -n +2); echo "P662 $1$s hp=$hp hits=$(H)"; }
K(){ ./client.sh $S key 1 >/dev/null 2>&1; sleep 3; }
