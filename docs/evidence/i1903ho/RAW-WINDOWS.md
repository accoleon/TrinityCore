# Raw windows of i1903ho

| file | md5 | content |
|---|---|---|
| `/home/accoleon/wowmidnight-runtime/evidence/i1903ho/bots-events-final.sqlite.zst` | 51222eab43f4d4269f6f3dc817d0affe | the slice's telemetry; run_id 5 is wave 1, run_id 6 wave 2 |

The `bot` table names wave 1's guids after wave 2's bots (deleted bots free their guids). `common.py` takes run 5's names from the
JSON file of `NAMES`; `heal.done` payloads (`target_guid`, `target`) give them.
