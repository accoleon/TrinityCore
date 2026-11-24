#!/usr/bin/env bash
# Item 1184: per-copy reading of the 12680 ride step from the slice's event db.
# usage: copies.sh <events.sqlite> <name>...
DB=$1; shift
for n in "$@"; do
  g=$(sqlite3 "$DB" "select guid from bot where name='$n'")
  q() { sqlite3 "$DB" "$1"; }
  holds=$(q "select count(*) from event where guid=$g and feature='approach' and type='hold'")
  eliteholds=$(q "select group_concat(json_extract(payload,'$.entry')||':'||json_extract(payload,'$.why'),' ') from event where guid=$g and feature='approach' and type='hold'")
  bo_c=$(q "select count(*) from event where guid=$g and feature='approach' and type='back_off' and json_extract(payload,'$.in_combat')=1")
  bo_n=$(q "select count(*) from event where guid=$g and feature='approach' and type='back_off' and coalesce(json_extract(payload,'$.in_combat'),0)=0")
  gos=$(q "select group_concat(json_extract(payload,'$.entry')||':ic='||json_extract(payload,'$.in_combat'),' ') from event where guid=$g and feature='approach' and type='go'")
  forced=$(q "select count(*) from event where guid=$g and feature='test' and type='enemycast'")
  kh=$(q "select count(*) from event where guid=$g and subsystem='Combat' and feature='damage' and type='taken' and json_extract(payload,'$.source_entry')=28683")
  ka=$(q "select count(*) from event where guid=$g and subsystem='Combat' and feature='target' and type='attack' and json_extract(payload,'$.entry')=28683")
  ride=$(q "select count(*) from event where guid=$g and feature='interact' and type='ride' and json_extract(payload,'$.result')='seated' and json_extract(payload,'$.quest')=12680")
  done12680=$(q "select count(*) from event where guid=$g and subsystem='Guide' and feature='step' and type='done' and json_extract(payload,'$.zygor_step')=32")
  deaths=$(q "select count(*) from event where guid=$g and feature='death' and type='died'")
  echo "$n guid=$g holds=$holds [$eliteholds] back_off(in_combat)=$bo_c back_off(out)=$bo_n go=[$gos] kitrik_hits=$kh kitrik_attack=$ka forced=$forced seated_12680=$ride step32_done=$done12680 deaths=$deaths"
done
