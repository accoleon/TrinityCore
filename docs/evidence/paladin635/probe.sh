# usage (repo root): bash stacks/active/slice-paladin635/tree/docs/evidence/paladin635/probe.sh <tag> [hol]
# Andra in world, dummy targeted, client defs loaded (NOTES.md "Probe"). In combat the Midnight client returns every aura
# as secret/none, so aura remaining (s) is read SERVER-side (console saveall + characters.character_aura.remainTime) and
# the override are read CLIENT-side; one .wth eval per checkpoint echoes both into Server.log as
# "WTH reply ... ok=1 ... <tag> <label> aura198034=.. aura1246643=.. aura427441=.. override375576=..".
. stacks/active/slice-paladin635/tree/docs/evidence/paladin635/w.sh
O=tools/observe/observe
K(){ ./client.sh slice-paladin635 key "$1" >/dev/null; }   # bar slot 1 = Divine Toll 375576 (GetActionInfo(1))
C(){ ./client.sh slice-paladin635 type "/cast $1" >/dev/null; }
S(){ $O slice-paladin635 console saveall >/dev/null; local s="" r
  for i in 198034 1246643 427441; do
    r=$($O slice-paladin635 db "SELECT ROUND(remainTime/1000,1) FROM character_aura WHERE guid=4 AND spell=$i" | tail -n +2)
    s="$s aura$i=${r:-none}"; done; echo "$s"; }
P(){ w "return '$tag $1$(S)'..' override375576='..tostring(C_Spell.GetOverrideSpell(375576))"; }
tag=$1; t0=$(date +%s.%N)
at(){ sleep "$(python3 -c "import time;print(max(0,$t0+$1-time.time()))")"; }
P "t-0"
K 1   # Divine Toll from its bar slot
at 3;  P "t+3"
C "Judgment"; sleep 1.6; C "Blessed Hammer"; sleep 1.6; C "Judgment"
if [ "$2" = hol ]; then
  at 6; P "before_hol"
  K 1   # the same slot: Hammer of Light while 1246643 overrides 375576
  sleep 1.5; P "after_hol"
fi
at 10; P "t+10"
C "Blessed Hammer"; sleep 2; C "Judgment"; sleep 2; C "Blessed Hammer"
at 21; P "t+21"
