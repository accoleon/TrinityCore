#!/bin/bash
# Log out (park) the members of every raid finder or Den of Nalorakk group whose run ended (a Group.run.end row),
# so a finished group does not stay online idle in its instance. The LFG harness parties re-queue on their own and
# are left alone. Prints one line per retired group and the logout reply count.
# usage: retire.sh <slice>
set -euo pipefail
S=$1
ROOT=/home/accoleon/wowmidnight
DB=$ROOT/stacks/active/$S/logs/worldserver/bots-events.sqlite
DONE=$ROOT/stacks/active/$S/logs/worldserver/retired-groups.txt
touch "$DONE"
sqlite3 -readonly "$DB" "SELECT DISTINCT json_extract(payload,'\$.group')||' '||json_extract(payload,'\$.instance_id') FROM event
  WHERE run_id=(SELECT max(run_id) FROM event) AND subsystem='Group' AND feature='run' AND type='end' AND json_extract(payload,'\$.lfg_dungeon') IN (3316, 3051)" |
while read -r grp inst; do
  grep -qx "$grp $inst" "$DONE" && continue
  guids=$(sqlite3 -readonly "$DB" "SELECT group_concat(DISTINCT guid) FROM event WHERE run_id=(SELECT max(run_id) FROM event) AND subsystem='Group' AND feature='run'
    AND type='enter' AND json_extract(payload,'\$.group')='$grp' AND json_extract(payload,'\$.instance_id')=$inst")
  [ -n "$guids" ] || continue
  names=$("$ROOT/tools/observe/observe" "$S" db "SELECT name FROM characters WHERE guid IN ($guids)" | tail -n +2)
  ok=$(printf '%s\n' $names | xargs -P 2 -I{} "$ROOT/tools/observe/observe" "$S" console "bots logout {}" | grep -c -i 'park\|logged out' || true)
  echo "$grp instance $inst: $(wc -w <<<"$names") members, $ok logout replies"
  echo "$grp $inst" >> "$DONE"
done
