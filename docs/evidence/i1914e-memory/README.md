# Memory of the worldserver after startup

Base 1f72efd8ec3f, candidate 3448969030e9, same slice database. The binary links jemalloc 5.3.1, not the
glibc allocator, so `malloc_info` and `malloc_trim` do not apply; its own counters and heap profile were used.

## Result

| | base | candidate |
|---|---|---|
| `RssAnon` + `VmSwap`, 20 s after "World initialized", median (range) of six paired boots | 7253 MB (7246-7277) | 3836 MB (3773-3960) |
| "World initialized", the same boots | 21-37 s, median 26.5 | 20-48 s, median 29.5 |
| processor time until the world is up, pairs 4, 5, 6, 7, 9 | 19.1, 21.8, 19.8, 19.8, 18.4 s | 15.9, 12.3, 18.0, 13.0, 10.7 s |

3.4 GB less. The wall time of a boot moves with the load of the host (28 to 56 during the boots): the candidate was
quicker in 5 of 8 pairs and slower in 3; in the slowest one a query on `quest_template_locale`, which no change touches, took 7.5 s
instead of 0.5 to 1. The processor time was lower in all five pairs that recorded it. `boots.tsv` has every boot.

## Where the memory is (base)

`steps.txt`: live bytes added by each step of `World::SetInitialWorldSettings`, base, candidate, candidate with `Load.Locales = 0`.
`owners-base.txt`, `owners-candidate.txt`: the heap profile by loading function; the listed functions hold 99 percent of the live bytes.

| part of 7150 MB `RssAnon` | MB |
|---|---|
| live allocations | 6743 |
| unused slots in partly filled allocator slabs (`active` - `allocated`) | 520 |
| allocator metadata | 81 |
| freed and not returned to the system (effect of a purge of all arenas) | 8 |

The rows add up to more than `RssAnon` because some pages of active slabs were never touched. A purge at the end of startup gains
nothing: it is not part of the change.

| step | base MB | candidate MB | owner |
|---|---|---|---|
| client data stores (`DB2Manager::LoadStores`) | 1843 | 1055 | core; 788 MB of it from ids the fork's SQL chose |
| query answers of creatures, gameobjects, quests | 1474 | 9 | core |
| locale strings | 837 | 490 | core |
| store indexes (`IndexLoadedStores`) | 817 | 49 | core, sized by the same ids |
| SpellInfo | 520 | 520 | core |
| creature spawns | 250 | 250 | core |
| bot framework (`BotMgr::Initialize`) | 194 | 172 | framework |
| creature templates | 165 | 164 | core |
| quests | 107 | 107 | core |
| loot, difficulty rows, gameobjects, scripts, SmartAI, items | 310 | 310 | core |

Framework code holds 201 MB (3 percent). The fork's 32 rows with far-off ids cost another 1560 MB.

## Changes, each its own commit

| commit | change | live MB |
|---|---|---|
| c790b86b986 | 30 `broadcast_text_duration` rows had ids up to 99304513. A store keeps one pointer for every id up to the largest (757 MB), and `_broadcastTextDurations.reserve(GetNumRows())` sized a hash table by the same figure. New ids 1000000 + text id; no reserve; a hotfix id that makes an index larger than 128 MB is logged | 1449 |
| f3b252a687d | the Telogrus teleport's SpellMisc and SpellEffect rows: id 2325707 instead of 9325707 | 107 |
| 13533960e15 | query answers are built when a client of that locale first asks (`QueryDataCache`) | 1465 |
| 3448969030e | a locale row reserves no strings for a column without a text | 347 |
| 4cb64804bc5 | the framework's spawn and loot lists return their spare room | 23 |

The split of the first two is computed from the index sizes; the others are step differences.

## Lookups

`dump.py` adds a dump to a build of each side; `lookups-summary.txt` is the candidate's, `lookups.diff` the difference. 399 stores (row count and a hash of
every record), the query answers of 227780 creatures, 110839 gameobjects and 48619 quests in 11 locales (`LOCALE_none` left out), 474514
text durations, 255936 other locale texts, 455578 spells, 177063 items, the bot spawn index in its order, and the source creatures of every fifth item.
One line differs: the hash of BroadcastTextDuration, whose record holds the changed id. `DBErrors.log` of the base and candidate startup is the same.

## Bots

`smoke.stage`, `smoke.txt` on 3448969030e9: three new warriors accepted, completed and handed in quest 28766; a finder party of
five entered Den of Nalorakk (map 2825) and fought there. No boss was pulled in the 100 s watched. One line in `DBErrors.log`
came after startup (`graveyard_zone`, zone 7503); other slices log it too.

## Tests

Full unit tests: 1906 cases passed, with new cases `QueryDataCache`, `LocaleStrings` and one in `BotSpawnIndex`.
`tidy gate` against the base: 12 of 12 files compared, 0 new findings, 19 existing. No header was analyzed on its own.

## Not proved

- No game client asked for a query answer. The bytes are the same; the handlers' send path was not run.
- A client that cached the teleport's old hotfix rows was not tried. The push id is unchanged.
- With `Load.Locales = 0` and a session of another locale, the old cache sent an empty answer; the new one sends the English text. Read from the code, not run.
- `.reload` of creature and quest templates was not run.

## Findings, not changed

- `Load.Locales = 0` on a server with English clients only: 505 MB less `RssAnon` (3641 to 3136). Players of other locales then see English names.
- `CacheDataQueries = 0` no longer saves anything worth a key change.
- Upstream's own `broadcast_text_duration` rows 10000000 and 10000001 still cost 76 MB of index.
- What stays large: DB2 records 638 MB (a localized string is twelve pointers, 96 bytes, in each record, with one locale loaded; ItemSparse 133,
  SpellEffect 85, BroadcastText 54), SpellInfo 533 MB (455578 objects of 896 bytes and their effects), creature spawns 251 MB (448 bytes a
  spawn, with empty tracking arrays and optionals), locale strings 490 MB (32 bytes a string object in vectors of twelve). Each needs a change of a stock structure.
- `BotSpawnIndex` and `GetCreatureSpawnIndex` hold the same creature spawns in two orders, about 15 MB each; one could serve both if
  the order of equal distances may change.

## Raw data

Below `/home/accoleon/wowmidnight-runtime/evidence/i1914e-memory/`; md5 sums in `RAW-WINDOWS.md`. `profile-build.patch` there makes the profiling build.
