#!/usr/bin/env bash
# Item 1313 staging (template: item 1184 stage.sh). Every quest the Death Knight Starter guide turns in before the
# staged step_order is rewarded in step order, the ones open at it added, then teleport to Salanar 28653 and
# `.bots guide stage`.
# usage: stage.sh A|B <name>:<faction>:<race> [...]
#   A: staged at the use row 36 with 12687 added by `.bots quest add` (no accept cast, no Realm of Shadows 52693).
#   B: staged at the accept row 34 with 12687 removed, so the bot accepts it from Salanar itself.
set -u
S=slice-i1313
cd /home/accoleon/wowmidnight
C() { tools/observe/observe $S console "$1" 2>&1 | tr '\n' ' ' | cut -c1-220; echo; }
DK="Leveling Guides\\Starter Guides\\Death Knight Starter"
WAVE=$1; shift
if [ "$WAVE" = A ]; then SO=36; else SO=34; fi
turnins() { tools/observe/observe $S db "SELECT quest_id FROM (SELECT quest_id, MIN(step_order) so FROM bot_guide_step WHERE guide LIKE '%Death Knight Starter' AND faction IN ('$1','Both') AND action='turnin' AND step_order < $2 GROUP BY quest_id) t ORDER BY so" | tail -n +2; }
accepts() { tools/observe/observe $S db "SELECT quest_id FROM (SELECT quest_id, MIN(step_order) so FROM bot_guide_step WHERE guide LIKE '%Death Knight Starter' AND faction IN ('$1','Both') AND action='accept' AND step_order < $2 AND quest_id NOT IN (SELECT quest_id FROM bot_guide_step WHERE guide LIKE '%Death Knight Starter' AND faction IN ('$1','Both') AND action='turnin' AND step_order < $2) GROUP BY quest_id) t ORDER BY so" | tail -n +2; }
NAMES=()
for b in "$@"; do IFS=: read n f r <<< "$b"; NAMES+=($n); C ".bots create $n $r 6"; C ".bots login $n"; done
tools/observe/observe $S wait --online $(IFS=,; echo "${NAMES[*]}") --timeout 120
one() {
  local n=$1 f=$2 q
  C ".bots goal $n questing"
  # Wave B: 12680 (turned in on row 34, before the accept) is rewarded too.
  for q in $(turnins $f $([ "$WAVE" = B ] && echo $((SO+1)) || echo $SO)); do echo "$n reward $q: $(C ".bots quest $n reward $q")"; done
  for q in $(accepts $f $([ "$WAVE" = B ] && echo $((SO+1)) || echo $SO) | { [ "$WAVE" = B ] && grep -vx 12687 || cat; }); do echo "$n add $q: $(C ".bots quest $n add $q")"; done
  [ "$WAVE" = B ] && C ".bots quest $n remove 12687"
  C ".bots teleport $n creature 28653"
  C ".bots guide stage $n $SO $DK"
}
for b in "$@"; do IFS=: read n f r <<< "$b"; one $n $f > /tmp/i1313-stage-$n.txt 2>&1 & done
wait
for b in "$@"; do IFS=: read n f r <<< "$b"; echo "== $n"; cat /tmp/i1313-stage-$n.txt; done
