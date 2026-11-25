#!/usr/bin/env bash
# rounds.sh <n>: <n> rounds of one summoned Frenzied Berserker 248684 (20x health, `bots summon`, 5% damage; 1% for the
# low-level bots) on every bot at once; the bot's own Retribution rotation fights it (Avenging Wrath / Wake of Ashes ->
# Radiant Glory wings, spenders). A summon despawns after 60 s; each round waits 62 s.
D=$(dirname "$0"); C=$D/con.sh; . $D/bots.sh
for r in $(seq 1 "${1:-1}"); do
  cmds=()
  for b in $ALL; do cmds+=("revive $b" "bots set $b hp 100"); done
  for b in $CRUS; do cmds+=("bots summon $b 248684 1 0.05"); done
  for b in $NOC; do cmds+=("bots summon $b 248684 1 0.01"); done
  echo "round $r $(date +%T)"
  $C "${cmds[@]}" | grep -i -e "fail" -e "not online" -e "error" -e "usage"
  cd /home/accoleon/wowmidnight && tools/observe/observe slice-i1217 wait --for 62 >/dev/null 2>&1; cd - >/dev/null
done
