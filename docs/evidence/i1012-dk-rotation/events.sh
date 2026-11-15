#!/usr/bin/env bash
# Item 1012: the counts this set quotes, read from the slice's bot event log (the rotation's
# cast / cast_refused / fight_end events live there, not in Bots.log; docs/bot-events.md).
# Usage: events.sh <bots-events.sqlite>
set -euo pipefail
DB=${1:?bots-events.sqlite}
q() { sqlite3 -readonly -header -separator ' | ' "$DB" "$1"; echo; }

echo "== Death Knight bots in the file"
q "SELECT b.guid, b.name FROM bot b WHERE b.name LIKE 'Zeal%' ORDER BY b.guid"

echo "== NO_POWER refusals by bot (every run in the file)"
q "SELECT guid, run_id, COUNT(*) AS no_power FROM event WHERE type = 'cast_refused'
   AND json_extract(payload, '$.result') = 'SPELL_FAILED_NO_POWER' GROUP BY guid, run_id"
q "SELECT COUNT(*) AS no_power_total FROM event WHERE type = 'cast_refused'
   AND json_extract(payload, '$.result') = 'SPELL_FAILED_NO_POWER' AND guid IN (SELECT guid FROM bot WHERE name LIKE 'Zeal%')"

echo "== cast_refused by result (Death Knight bots)"
q "SELECT guid, json_extract(payload, '$.spell') AS spell, json_extract(payload, '$.result') AS result, COUNT(*) AS n
   FROM event WHERE type = 'cast_refused' AND guid IN (SELECT guid FROM bot WHERE name LIKE 'Zeal%') GROUP BY 1, 2, 3"

echo "== fight_end by bot, entry, result, level"
q "SELECT guid, level, json_extract(payload, '$.entry') AS entry, json_extract(payload, '$.result') AS result, COUNT(*) AS n
   FROM event WHERE type = 'fight_end' AND guid IN (SELECT guid FROM bot WHERE name LIKE 'Zeal%') GROUP BY 1, 2, 3, 4"

echo "== fight_end won against Abyssal Zealot 137215"
q "SELECT id, run_id, guid, level, strftime('%Y-%m-%dT%H:%M:%SZ', t / 1000, 'unixepoch') AS utc, payload FROM event
   WHERE type = 'fight_end' AND json_extract(payload, '$.entry') = 137215 AND json_extract(payload, '$.result') = 'won'"

echo "== rotation casts by bot and spell"
q "SELECT guid, json_extract(payload, '$.spell') AS spell, COUNT(*) AS n FROM event
   WHERE type IN ('cast_verified', 'cast_unverified') AND guid IN (SELECT guid FROM bot WHERE name LIKE 'Zeal%')
   GROUP BY 1, 2 ORDER BY 1, 3 DESC"

echo "== retreats: how they ended"
q "SELECT json_extract(payload, '$.ended_by') AS ended_by, COUNT(*) AS n FROM event
   WHERE feature = 'retreat' AND type = 'end' AND guid IN (SELECT guid FROM bot WHERE name LIKE 'Zeal%') GROUP BY 1"

echo "== retreat starts: attackers, projected time to die vs time to kill"
q "SELECT guid, json_extract(payload, '$.attackers') AS attackers, COUNT(*) AS n,
   ROUND(AVG(json_extract(payload, '$.ttd_s')), 1) AS avg_ttd_s, ROUND(AVG(json_extract(payload, '$.ttk_s')), 1) AS avg_ttk_s
   FROM event WHERE feature = 'retreat' AND type = 'start' AND guid IN (SELECT guid FROM bot WHERE name LIKE 'Zeal%') GROUP BY 1, 2"
