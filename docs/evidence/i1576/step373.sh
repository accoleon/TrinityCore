#!/usr/bin/env bash
# Prints one test bot's step-373 window from the slice's bot event log: the item use, the credit, fights and
# deaths involving the Twisted Ancient (186194), and the hazard gates. Usage: step373.sh <bot name> [since UTC 'YYYY-MM-DD HH:MM:SS']
set -euo pipefail
F=/home/accoleon/wowmidnight/stacks/active/slice-i1576/logs/worldserver/bots-events.sqlite
G=$(sqlite3 -readonly "$F" "SELECT guid FROM bot WHERE name='$1'")
S=${2:-2026-12-08 00:00:00}
sqlite3 -readonly "$F" "SELECT substr(datetime(t/1000,'unixepoch','-8 hours'),12,8)||' PST', subsystem||'.'||feature||'.'||type, round(x,1), round(y,1), substr(payload,1,330) FROM event WHERE guid=$G AND t >= strftime('%s','$S')*1000
 AND ((feature='interact' AND type='use') OR (feature='quest' AND type='objective') OR (feature='step' AND type IN ('open','done'))
   OR feature='death' OR (type='fight_end') OR type IN ('pull_refused','back_off') OR (type='cast' AND payload LIKE '%strike_hazard%')
   OR (feature='damage' AND type='done' AND payload LIKE '%\"target_entry\":186194%'))
 ORDER BY t" | cut -c1-420
