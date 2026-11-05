#!/usr/bin/env bash
# Item 705 run 12 acceptance over the slice's bot event log (read-only).
#   acceptance.sh [events.sqlite]   default: stacks/active/slice-i705/logs/worldserver/bots-events.sqlite
# run_id 3 = unchanged build 9a9927c75952 (counterfactual); run_id 5 = 10ebccaefe; run_id 7 = 27b1dd0665 (final).
set -uo pipefail
E=${1:-$HOME/wowmidnight/stacks/active/slice-i705/logs/worldserver/bots-events.sqlite}
q() { sqlite3 -readonly "$E" "$1"; }
fails=0
check() { # check <label> <value> <op> <want>
    local ok=0
    case $3 in '>=') [ "$2" -ge "$4" ] && ok=1;; '<=') [ "$2" -le "$4" ] && ok=1;; '==') [ "$2" -eq "$4" ] && ok=1;; esac
    printf '%-4s %-78s %s %s %s\n' "$([ $ok = 1 ] && echo PASS || echo FAIL)" "$1" "$2" "$3" "$4"; [ $ok = 1 ] || fails=$((fails+1))
}
W="(SELECT guid FROM bot WHERE name='Wstwo')"; S="(SELECT guid FROM bot WHERE name='Wsone')"
win="t BETWEEN strftime('%s','2026-11-05 22:09:20')*1000 AND strftime('%s','2026-11-05 22:14:25')*1000"
echo "== counterfactual, unchanged build (run 3), Wstwo staged on the ship-2 deck at 22:09:20Z, 5 min"
check "Wstwo walk_reject reason fall on map 654 in the window" "$(q "SELECT count(*) FROM event WHERE run_id=3 AND guid=$W AND type='walk_reject' AND json_extract(payload,'\$.reason')='fall' AND $win")" '>=' 1
check "Wstwo step 164 done in the window" "$(q "SELECT count(*) FROM event WHERE run_id=3 AND guid=$W AND feature='step' AND type='done' AND json_extract(payload,'\$.step')=164 AND $win")" '==' 0
check "Wstwo hop_failed stop at step 164 (22:03:07Z staging)" "$(q "SELECT count(*) FROM event WHERE run_id=3 AND guid=$W AND type='trip_close' AND json_extract(payload,'\$.outcome')='hop_failed'")" '>=' 1
check "nav_link events on the unchanged build" "$(q "SELECT count(*) FROM event WHERE run_id=3 AND type='nav_link'")" '==' 0
echo "== fixed build 27b1dd0665 (run 7)"
check "Wstwo step 164 open->done ms (staged 22:29:49Z)" "$(q "SELECT json_extract(payload,'\$.ms') FROM event WHERE run_id=7 AND guid=$W AND type='done' AND json_extract(payload,'\$.step')=164" | head -1)" '<=' 30000
check "Wstwo hops link 4 (ship 2 deck -> stair)" "$(q "SELECT count(*) FROM event WHERE run_id=7 AND guid=$W AND type='nav_link' AND json_extract(payload,'\$.link')=4 AND json_extract(payload,'\$.phase')='hop'")" '>=' 1
check "Wstwo trip to Morris 36399 arrives in the hold (z < 10)" "$(q "SELECT count(*) FROM event WHERE run_id=7 AND guid=$W AND type='trip_close' AND json_extract(payload,'\$.outcome')='arrived' AND z < 10 AND t > (SELECT min(t) FROM event WHERE run_id=7 AND guid=$W AND type='open' AND json_extract(payload,'\$.step')=165)")" '>=' 1
check "Wsone takes link 3 (ship 1 deck edge) and step 159 done" "$(q "SELECT count(*) FROM event WHERE run_id=7 AND guid=$S AND ((type='nav_link' AND json_extract(payload,'\$.link')=3) OR (type='done' AND json_extract(payload,'\$.step')=159))")" '>=' 2
check "max walk_reject per bot-minute on map 654" "$(q "SELECT coalesce(max(n),0) FROM (SELECT guid, t/60000, count(*) n FROM event WHERE run_id=7 AND type='walk_reject' AND map=654 GROUP BY 1,2)")" '<=' 20
check "Guide.quest.objective 14382 object 36399 0->1 (Morris)" "$(q "SELECT count(*) FROM event WHERE run_id=7 AND type='objective' AND json_extract(payload,'\$.quest')=14382 AND json_extract(payload,'\$.object')=36399 AND json_extract(payload,'\$.to')=1")" '>=' 1
check "Wstwo step 165 done" "$(q "SELECT count(*) FROM event WHERE run_id=7 AND guid=$W AND type='done' AND json_extract(payload,'\$.step')=165")" '>=' 1
check "14382 turned_in" "$(q "SELECT count(*) FROM event WHERE run_id>=5 AND type='turned_in' AND json_extract(payload,'\$.quest')=14382")" '>=' 1
echo "== fixed build 10ebccaefe (run 5): ship 1"
check "Wsone 36397 0->1 (Anson), after a Travel leg into the hold" "$(q "SELECT count(*) FROM event WHERE run_id=5 AND guid=$S AND type='objective' AND json_extract(payload,'\$.object')=36397 AND json_extract(payload,'\$.to')=1 AND EXISTS (SELECT 1 FROM event l WHERE l.run_id=5 AND l.guid=$S AND l.type='leg' AND json_extract(l.payload,'\$.caller')='quest' AND json_extract(l.payload,'\$.dst_z') < 2 AND l.t < event.t)")" '>=' 1
echo "fails: $fails"
exit $((fails > 0))
