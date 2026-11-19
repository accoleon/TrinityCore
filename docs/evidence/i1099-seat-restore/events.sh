#!/usr/bin/env bash
# Item 1099: the structured rows this set cites, read from the slice's event log (read-only).
# usage: events.sh <bots-events.sqlite> <since 'YYYY-MM-DD HH:MM:SS' UTC>
f=$1; since=$2
sqlite3 -readonly "$f" "SELECT datetime(t/1000,'unixepoch'), (SELECT name FROM bot WHERE bot.guid = event.guid),
  subsystem||'.'||feature||'.'||type, payload FROM event
  WHERE t >= strftime('%s','$since')*1000 AND (
    (subsystem='Pool' AND feature='logout')
    OR type='spec_set'
    OR (subsystem='Group' AND feature='finder' AND (payload LIKE '%seat_%' OR payload LIKE '%\"requeued\"%' OR payload LIKE '%\"joined\"%' OR (type='stale' AND payload NOT LIKE '%watching%')))
    OR (subsystem='Group' AND feature='run' AND (type='end' OR (type='leave' AND payload NOT LIKE '%left_run%') OR (type='enter' AND payload LIKE '%\"start\"%')))
    OR (subsystem='Group' AND feature='pull' AND type='pull' AND payload LIKE '%\"pull_n\":1,%' AND payload LIKE '%\"pulling\"%'))
  ORDER BY t"
