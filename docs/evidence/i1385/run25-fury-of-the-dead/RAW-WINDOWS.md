# Run 25 raw windows

Archived under `stacks/evidence-archive-2026-12-09/docs/evidence/i1385/run25-fury-of-the-dead/` (slice i1385ah, the
boot of binary 519a8c272df5+ that applied `2026_12_09_02_hotfixes_stale_build_69497_hotfixes.sql` and
`2026_12_09_15_world_venomous_abyss_fury_of_the_dead.sql` and ran both wing 4 raid finder attempts).

| file | md5 | what |
|---|---|---|
| `Server.log.gz` | cb4eb84cd568d5f220771550e27996d7 | the boot's Server.log: the updater lines for both migrations and the four `BotEncounterReport: encounter N ... closed kill` lines |
| `Bots.log.gz` | 8b41ac2aa29dd93f7228007813becb02 | the boot's Bots.log (attempts gh and gi) |
| `bots-events.sqlite` | 07da03ff166b4fb3811b6a8ded8c7fe8 | `sqlite3 .backup` of the slice event log: encounters 1-4 (the `encounter` reports in this set) and the `Group.finder` rows |
| `stale-hotfixes-before.jsonl` | 2f41a8b19ea684a3504da944511723c4 | `stale_hotfixes.py` output before the migration: one JSON row per stale hotfix record with every differing column |
| `research-findings.md` | 5699d59a54e318db33796c7c8f3e4cda | the web research on Fury of the Dead (Wowhead quest 96794, spell 1296934, NPC 265781; the 1 % per week from 2026-09-15 schedule) |
| `wcl-raw/` | - | the cached Warcraft Logs responses `wcl_fury.py` read (`wcl-fury-of-the-dead.json`) |

`stale_hotfixes.py <tree> <out.jsonl> [tolerance]` compares every hotfixes table the server loads (statement and
column list from `HotfixDatabase.cpp`, file from `DB2Stores.cpp`) against `data/dbc/enUS` through `wowdb2`: the latest
`hotfix_data` push per record, Valid rows compared column by column (floats at 1e-5 relative, integers modulo their
width, strings with `\r\n` folded), RecordRemoved pushes checked for a record the file still holds. Tables the server
does not load (blob-only, e.g. `SoundKitEntry`, `Spell`) and `_locale` tables are not compared.
