#!/usr/bin/env bash
# Item 995: the event-log half of predict-on.check / predict-off.check. Usage: predict-events.sh on|off <bots-events.sqlite> [run_id]
# run_id defaults to the newest run. Exit 0 all pass.
set -u
mode=$1; db=$2
run=${3:-$(sqlite3 -readonly "$db" "select max(run_id) from event")}
q() { sqlite3 -readonly "$db" "$1"; }
fail=0
chk() { # name, sql, op, want
  got=$(q "$2"); if [ "$got" "$3" "$4" ]; then echo "PASS $1: $got $3 $4"; else echo "FAIL $1: $got (want $3 $4)"; fail=1; fi; }
R="run_id=$run"
chk "heal_predict startup" "select count(*) from event where $R and feature='startup' and type='heal_predict'" -eq 1
chk "heal_learned_load startup" "select count(*) from event where $R and feature='startup' and type='heal_learned_load'" -eq 1
chk "rotation_manager refused 0" "select count(*) from event where $R and type='rotation_manager' and json_extract(payload,'\$.refused')=0 and json_extract(payload,'\$.dsl_rules')>0" -eq 1
if [ "$mode" = on ]; then
  chk "heal_incoming on" "select count(*) from event where $R and type='heal_incoming' and json_extract(payload,'\$.on')=1" -eq 1
  chk "heal.cast with loss_pct" "select count(*) from event where $R and feature='heal' and type='cast' and json_extract(payload,'\$.loss_pct') is not null" -ge 1
  chk "heal.cast with predicted text" "select count(*) from event where $R and feature='heal' and type='cast' and json_extract(payload,'\$.predicted')!=''" -ge 1
  chk "enemy_timer rows" "select count(*) from event where $R and feature='heal' and type='enemy_timer'" -ge 1
else
  chk "heal_incoming off" "select count(*) from event where $R and type='heal_incoming' and json_extract(payload,'\$.on')=0" -eq 1
  chk "enemy_timer rows" "select count(*) from event where $R and feature='heal' and type='enemy_timer'" -eq 0
  chk "heal.cast loss fields" "select count(*) from event where $R and feature='heal' and type='cast' and (json_extract(payload,'\$.loss_pct') is not null or json_extract(payload,'\$.predicted') is not null)" -eq 0
  chk "heal.cast rows (key 0 still heals)" "select count(*) from event where $R and feature='heal' and type='cast'" -ge 1
fi
exit $fail
