#!/usr/bin/env bash
# Item 1184 staging (from item 1178 run 3, Death Knight part): bots arrive as a real route leaves them - every quest
# the guide turns in before step_order 32 credited (`.bots quest reward`, in step order), the open ones added, 12680
# removed so the guide's own accept re-takes it, then `.bots guide stage <bot> 32`.
# usage: stage.sh <prefix>   (one wave: 4 Death Knights, two Horde, two Alliance)
set -u
P=$1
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
mk ${P}dkorc 2 6; mk ${P}dkund 5 6; mk ${P}dkhum 1 6; mk ${P}dkdwf 3 6
tools/observe/observe $S wait --online ${P}dkorc,${P}dkund,${P}dkhum,${P}dkdwf --timeout 120
for b in ${P}dkorc ${P}dkund ${P}dkhum ${P}dkdwf; do C ".bots goal $b questing"; done
for b in ${P}dkorc:Horde ${P}dkund:Horde ${P}dkhum:Alliance ${P}dkdwf:Alliance; do
  IFS=: read n f <<< "$b"
  for q in $(turnins "Death Knight Starter" $f 32); do echo "$n reward $q: $(C ".bots quest $n reward $q")"; done
  for q in $(accepts "Death Knight Starter" $f 32); do echo "$n add $q: $(C ".bots quest $n add $q")"; done
  # 12678 (step_order 29-30, kill) and 12679 (31, collect) as the route leaves them at step_order 32: complete.
  C ".bots quest $n complete 12678"; C ".bots quest $n complete 12679"
  C ".bots quest $n remove 12680"
  C ".bots teleport $n creature 28647"
  C ".bots guide stage $n 32 $DK"
done
