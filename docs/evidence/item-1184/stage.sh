#!/usr/bin/env bash
# Item 1184 staging (from item 1178 run 3, Death Knight part): bots arrive as a real route leaves them - every quest
# the guide turns in before step_order 32 credited (`.bots quest reward`, in step order), the open ones added, 12680
# removed so the guide's own accept re-takes it, then `.bots guide stage <bot> 32`.
# usage: stage.sh <prefix> [<prefix> ...]   (each prefix one wave: 4 Death Knights, two Horde, two Alliance)
# Two phases: every bot's quest credits first, then the teleport and `guide stage` of all of them back to back, so
# the waves reach the approach together (the 8-bot cost reading).
set -u
S=slice-i1184
cd /home/accoleon/wowmidnight
C() { tools/observe/observe $S console "$1" 2>&1 | tr '\n' ' ' | cut -c1-220; echo; }
DK="Leveling Guides\\Starter Guides\\Death Knight Starter"
turnins() { # guide-like faction before
  tools/observe/observe $S db "SELECT quest_id FROM (SELECT quest_id, MIN(step_order) so FROM bot_guide_step WHERE guide LIKE '%$1' AND faction IN ('$2','Both') AND action='turnin' AND step_order < $3 GROUP BY quest_id) t ORDER BY so" | tail -n +2
}
accepts() { # quests accepted before the step and not turned in before it
  tools/observe/observe $S db "SELECT quest_id FROM (SELECT quest_id, MIN(step_order) so FROM bot_guide_step WHERE guide LIKE '%$1' AND faction IN ('$2','Both') AND action='accept' AND step_order < $3 AND quest_id NOT IN (SELECT quest_id FROM bot_guide_step WHERE guide LIKE '%$1' AND faction IN ('$2','Both') AND action='turnin' AND step_order < $3) GROUP BY quest_id) t ORDER BY so" | tail -n +2
}
mk() { C ".bots create $1 $2 $3"; C ".bots login $1"; }
BOTS=(); for P in "$@"; do BOTS+=(${P}dkorc:Horde:2 ${P}dkund:Horde:5 ${P}dkhum:Alliance:1 ${P}dkdwf:Alliance:3); done
NAMES=(); for b in "${BOTS[@]}"; do IFS=: read n f r <<< "$b"; NAMES+=($n); [ -n "${SKIP_CREATE:-}" ] || mk $n $r 6; done
tools/observe/observe $S wait --online $(IFS=,; echo "${NAMES[*]}") --timeout 120
[ -n "${SKIP_CREATE:-}" ] || for n in "${NAMES[@]}"; do C ".bots goal $n questing"; done
credit_one() { # bot faction
  local n=$1 f=$2 q
  for q in $(turnins "Death Knight Starter" $f 32); do echo "$n reward $q: $(C ".bots quest $n reward $q")"; done
  for q in $(accepts "Death Knight Starter" $f 32); do echo "$n add $q: $(C ".bots quest $n add $q")"; done
  # 12678 (step_order 29-30, kill) and 12679 (31, collect) as the route leaves them at step_order 32: complete.
  C ".bots quest $n complete 12678"; C ".bots quest $n complete 12679"
}
# The credits of every bot in parallel (one console call is ~2 s), then the stage of all of them back to back.
for b in "${BOTS[@]}"; do IFS=: read n f r <<< "$b"; [ -n "${SKIP_CREDIT:-}" ] && [[ " $SKIP_CREDIT " == *" $n "* ]] && continue; credit_one $n $f > /tmp/i1184-credit-$n.txt 2>&1 & done
wait
for n in "${NAMES[@]}"; do
  C ".bots quest $n remove 12680"
  C ".bots teleport $n creature 28647"
  C ".bots guide stage $n 32 $DK"
done
# FORCE="<bot> ...": a forced fight during an elite hold for these copies (force.sh, detached).
for n in ${FORCE:-}; do nohup /home/accoleon/wowmidnight/stacks/active/slice-i1184/tree/docs/evidence/item-1184/force.sh "$n" > "/tmp/i1184-force-$n.txt" 2>&1 & done
