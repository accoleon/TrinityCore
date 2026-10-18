# usage (repo root): bash stacks/active/slice-paladin663/tree/docs/evidence/paladin663/probe.sh <tag>
# Andra = bot, Protection (bots spec Andra protection), 386738/386732 talented. For each spell: remove 386730, cast the spell on self
# via `.bots cast`, then READ the aura list with a cast of a NON-paladin dummy id (99999999 -> unavailable; a paladin cast would itself
# proc 386732, e.g. bots cast Andra 465 does). Prints "<tag> <spell> 386730=present|absent".
P=slice-paladin663; O=tools/observe/observe
has(){ $O $P console 'bots cast Andra 99999999' | grep -o -E 'auras: .*' | grep -q -E '\b386730\b' && echo present || echo absent; }
tag=$1; shift
for s in "${@:-20271 204019 35395 53595 53600 31935 85673 465 26573 1044 375576}"; do
  for sp in $s; do
  $O $P console "bots set Andra unaura 386730" >/dev/null
  pre=$(has)
  $O $P console "bots cast Andra $sp" | grep -o -E 'cast [0-9]+ on [A-Za-z]+: result [0-9]+' | tr '\n' ' '
  sleep 0.6
  echo "$tag spell=$sp before=$pre after=$(has)"
  sleep 1.5
  done
done
