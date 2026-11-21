#!/bin/bash
# usage: i1109ev.sh <min_id> [feature-regex]
DB=/home/accoleon/wowmidnight/stacks/active/i1109/logs/worldserver/bots-events.sqlite
sqlite3 -readonly "$DB" "SELECT id, datetime(t/1000,'unixepoch','localtime'), subsystem||'.'||feature||'.'||type, substr(payload,1,${3:-400}) FROM event WHERE guid=18 AND id>=${1:-0} AND (feature IN ('transport','step','plan','flight','cursor','quest') ) ORDER BY id"
