#!/bin/bash
# metrics.sh <slice> <bot>... : 14222 kill span and deaths per bot
S=$1; shift; D=/home/accoleon/wowmidnight-runtime/stacks/active/$S/logs/worldserver
for N in "$@"; do
 g=$(sqlite3 -readonly $D/bots-events.sqlite "SELECT guid FROM bot WHERE name='$N'")
 sqlite3 -readonly $D/bots-events.sqlite "WITH o AS (SELECT t, json_extract(payload,'$.to') k FROM event WHERE guid=$g AND type='objective' AND json_extract(payload,'$.quest')=14222 AND json_extract(payload,'$.to')>0)
 SELECT '$N', (SELECT level FROM event WHERE guid=$g AND type='open' AND json_extract(payload,'$.step')=115 LIMIT 1) AS lvl,
  (SELECT datetime(min(t)/1000,'unixepoch') FROM event WHERE guid=$g AND type='open' AND json_extract(payload,'$.step')=115) AS step_open,
  (SELECT datetime(min(t)/1000,'unixepoch') FROM o WHERE k=1) AS first_credit,
  (SELECT datetime(min(t)/1000,'unixepoch') FROM o WHERE k=8) AS eighth_credit,
  (SELECT round((max(t)-min(t))/1000.0,1) FROM o) AS span_s,
  (SELECT round((max(t)-min(t))/1000.0/7,1) FROM o) AS s_per_kill,
  (SELECT group_concat(round(t/1000.0 - (SELECT min(t) FROM o)/1000.0,1),' ') FROM o) AS credit_offsets,
  (SELECT datetime(t/1000,'unixepoch') FROM event WHERE guid=$g AND type='turned_in' AND json_extract(payload,'$.quest')=14222) AS turned_in;"
 echo "  deaths at step 115: $(grep -h "Bot '$N' resurrected at guide step 115 " $D/Bots.log* | wc -l)  (DIED lines to 35627: $(grep -h "Bot '$N' DIED: killer 'Frenzied Stalker'" $D/Bots.log* | wc -l))"
done
