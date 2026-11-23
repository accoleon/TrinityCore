#!/bin/bash
# Item 1147 acceptance extract from the slice's bots-events.sqlite: per pass (bot, window from its last `.bots guide stage`
# to the turn-in, PST) the walk_out / walk_in rows, steps 115-117 done, mount, flight launch (with the walk_line hostiles
# just before it), landing, every 42656 engage, every death, every step failure, and every travel plan or steer leg toward
# the door point (-11128.0, 568.1) after step 115 was passed or done.
DB=/home/accoleon/wowmidnight/stacks/active/slice-i1147/logs/worldserver/bots-events.sqlite
day=$(TZ=America/Los_Angeles date +%Y-%m-%d)
ms(){ echo $(( $(TZ=America/Los_Angeles date -d "$day $1" +%s) * 1000 )); }
q(){ sqlite3 -readonly -separator ' | ' "$DB" "$1"; }
T="strftime('%H:%M:%f', e.t/1000.0 - 8*3600, 'unixepoch')"
pass(){ local label=$1 bot=$2 from=$(ms $3) to=$(ms $4)
  echo "== $label | $bot | $3 .. $4 PST"
  q "SELECT e.id, $T, e.subsystem||'.'||e.feature||'.'||e.type, printf('(%.1f, %.1f, %.1f)', e.x, e.y, e.z),
       CASE WHEN e.type IN ('walk_out','walk_in') THEN json_extract(e.payload,'\$.phase')||' row '||json_extract(e.payload,'\$.row')
              ||COALESCE(' prev_indoor_column='||json_extract(e.payload,'\$.prev_indoor_column')||' next_indoor_column='||json_extract(e.payload,'\$.next_indoor_column')
              ||' bot_indoors='||json_extract(e.payload,'\$.bot_indoors')||' bot_indoor_column='||json_extract(e.payload,'\$.bot_indoor_column')||' row_dist='||printf('%.1f',json_extract(e.payload,'\$.row_dist')),'')
            WHEN e.type='done' THEN 'step '||json_extract(e.payload,'\$.step')||' ms '||json_extract(e.payload,'\$.ms')
            WHEN e.type='mount' THEN 'mounted='||json_extract(e.payload,'\$.mounted')||' '||json_extract(e.payload,'\$.summary')
            WHEN e.type='leg' THEN json_extract(e.payload,'\$.result')||COALESCE(' '||printf('%.0f',json_extract(e.payload,'\$.dist'))||' yd','')||' to ('||printf('%.1f, %.1f',json_extract(e.payload,'\$.to_x'),json_extract(e.payload,'\$.to_y'))||')'
            WHEN e.type='walk_line' THEN 'hostiles '||json_extract(e.payload,'\$.hostiles')||': '||COALESCE(json_extract(e.payload,'\$.who'),'')
            WHEN e.type='engage' THEN json_extract(e.payload,'\$.entry')||' '||json_extract(e.payload,'\$.guid')||' '||json_extract(e.payload,'\$.started_by')||' at '||printf('%.1f',json_extract(e.payload,'\$.distance'))||' yd'
            WHEN e.type='died' THEN 'killer '||json_extract(e.payload,'\$.killer_entry')||' '||json_extract(e.payload,'\$.killer_name')
            WHEN e.type='failed' THEN 'step '||json_extract(e.payload,'\$.step')||' '||json_extract(e.payload,'\$.reason')
            ELSE substr(e.payload,1,120) END
     FROM event e JOIN bot b ON b.guid=e.guid WHERE b.name='$bot' AND e.t BETWEEN $from AND $to AND (
       (e.subsystem='Guide' AND e.feature='step' AND e.type IN ('walk_out','walk_in','failed'))
       OR (e.subsystem='Guide' AND e.feature='step' AND e.type='done' AND json_extract(e.payload,'\$.step') BETWEEN 115 AND 117)
       OR (e.subsystem='Travel' AND e.feature='executor' AND e.type='mount')
       OR (e.subsystem='Travel' AND e.feature='flight' AND e.type='leg' AND json_extract(e.payload,'\$.result') IN ('launched','landed'))
       OR (e.subsystem='Travel' AND e.feature='flight' AND e.type='walk_line' AND EXISTS (SELECT 1 FROM event l WHERE l.guid=e.guid AND l.id>e.id AND l.id<=e.id+3
            AND l.feature='flight' AND l.type='leg' AND json_extract(l.payload,'\$.result')='launched'))
       OR (e.subsystem='Combat' AND e.type='engage' AND json_extract(e.payload,'\$.entry')=42656)
       OR (e.subsystem='Combat' AND e.feature='death' AND e.type='died'))
     ORDER BY e.id"
  echo "-- travel plans / steer legs toward the door point (-11128.0, 568.1) after step 115 was passed or done:"
  q "SELECT COUNT(*) FROM event e JOIN bot b ON b.guid=e.guid WHERE b.name='$bot' AND e.t BETWEEN $from AND $to
       AND e.t > (SELECT MIN(s.t) FROM event s WHERE s.guid=e.guid AND s.t BETWEEN $from AND $to AND s.feature='step'
                  AND ((s.type='walk_out' AND json_extract(s.payload,'\$.phase')='passed') OR (s.type='done' AND json_extract(s.payload,'\$.step')=115)))
       AND ((e.type='planned' AND abs(json_extract(e.payload,'\$.to_x')+11128.0)<3 AND abs(json_extract(e.payload,'\$.to_y')-568.1)<3)
         OR (e.feature='steer' AND e.type='leg' AND abs(json_extract(e.payload,'\$.dst_x')+11128.0)<3 AND abs(json_extract(e.payload,'\$.dst_y')-568.1)<3))"
}
echo "# Item 1147 acceptance on build aecc1351b9 (slice-i1147), generated $(TZ=America/Los_Angeles date '+%Y-%m-%d %H:%M:%S %Z')"
pass "outdoor pass A (spot 2: -11090.0, 545.0)" Yves 12:26:52 12:27:01
pass "outdoor pass B (spot 1: -11106.6, 551.8; Mercenary engaged at the spot)" Phillip 12:27:03 12:27:39
pass "outdoor pass C (spot 2: -11090.0, 545.0)" Phillip 12:28:36 12:28:46
pass "inside pass D (top floor; aura 79528 removed)" Yves 12:28:25 12:30:40
pass "inside pass E (top floor; the bot's own Potion of Shrouding kept)" Yves 12:32:07 12:32:45
pass "inside pass F (top floor; the bot's own Potion of Shrouding kept)" Phillip 12:32:16 12:32:45
echo "== Guide.step.failed step_kills_bot / any death by 42656, whole run (12:23:00 .. now)"
q "SELECT e.id, $T, b.name, e.subsystem||'.'||e.feature||'.'||e.type, substr(e.payload,1,160) FROM event e JOIN bot b ON b.guid=e.guid
   WHERE b.name IN ('Phillip','Yves') AND e.t >= $(ms 12:23:00) AND ((e.type='failed' AND e.payload LIKE '%step_kills_bot%')
   OR (e.type='died' AND json_extract(e.payload,'\$.killer_entry')=42656))"
echo "(end; empty above = none)"
