# usage (repo root): . stacks/active/slice-paladin662/tree/docs/evidence/paladin662/probe.sh ; S <tag>
# S = server-side aura read (saveall + character_aura) + Holy Power, echoed to the console log line "P662 <tag> ..."
O=tools/observe/observe; SL=slice-paladin662
S(){ $O $SL console saveall >/dev/null; local s="" r
  for i in 433674 433732 427441 1246643 425518; do
    r=$($O $SL db "SELECT stackCount FROM character_aura WHERE guid=4 AND spell=$i" | tail -n +2)
    s="$s a$i=${r:-none}"; done
  hp=$($O $SL db "SELECT power1 FROM characters WHERE guid=4" | tail -n +2)  # placeholder, see HP()
  echo "P662 $1$s"; }
