# Item 515 fix - Essence gates on the Preservation ladder (slice essence515)

## Changes
- `sql/updates/characters/master/2026_10_16_04_characters_native_preservation_essence_gates.sql`: native/1468 row from `build/rotation/bot_rotation_strategies.sql` (Echo `power(19) >= 2`, Emerald Blossom `power(19) >= 3`). Applied by the updater (`updates` row read back); `SELECT LOCATE('power(19)',ladder)` = 2681; `wow-sql-migration check` verdict ok.
- `BotRotationMgr.h/.cpp`: NO_POWER log bucket is now `unordered_map<spellId,bucket> NoPowerLogBucket` (one entry per spell, cleared in Reset), still once per 5 s per spell; other results keep the once-per-level key in `RefusalLogged`.
- Boot line: `Bot rotation manager loaded 2 strategy(ies), 91 spec ladder(s), 1687 step(s) ...; 91 DSL ladder(s) of 1776 rule(s) and 0 refused`.

## Setup
Slice conf: AutoLogin 0/0, QueueWithoutPlayer=1, DungeonId=12, CombatMetrics=1; Dervis (guid 152) characters.level=30 offline, 5 bots logged in, chromietime cata, `bots rotation Dervis preservation`.
**Run 1** started with the healer at 91/3870 mana (the offline level bump again leaves a near-empty saved pool - same carried-in state as run 1 of the diagnosis). Rest of run 1: 4 fights, 3 wipes.
**Run 2**: `.bots logout Dervis`, `UPDATE characters SET health=8256,power1=3870` while offline, `.bots login`, rotation re-set: first fight start 3870/3870 e5. Ended at wipe 3 of the run (3-wipe stop; no clear).

## Per-fight table (Dervis; start/end mana, essence)
Run 1 (carried-in low mana):
| fight | start | end | outcome |
|---|---|---|---|
| ..5221796869 | 91 e5 | 60 e1 | won |
| ..5272128525 | 108 e2 | 62 e1 | died |
| ..5294148623 | 3777 e0 | 3608 e1 | died |
| ..5303585811 | 3797 e3 | 3701 e2 | evaded |
Run 2 (full start):
| fight | start | end | outcome |
|---|---|---|---|
| ..0694689 | 3870 e5 | 3156 e1 | won |
| ..2868892 | 3785 e3 | 3717 e2 | died |
| ..4580776 | 3221 e1 | 3087 e5 | won |
| ..8620973 | 3183 e5 | 3225 e3 | won (wipe 3 followed) |

## NO_POWER refusals (`run1-no-power.txt`, `run2-no-power.txt`)
- Run 2: 16 total, **0** for 364343|355913|366155|361469|360995 (`grep "REFUSED by the core: SPELL_FAILED_NO_POWER" run2 | grep -cE "364343|355913|366155|361469|360995"` -> 0). Others: 184367 x12, 6343 x2, 163201 x1, 6572 x1 (other bots' spells).
- Run 1: 15 Dervis refusals, all in the first two fights at 43-108 mana (mana-short: 360995, 361469, 366155, 355936, 357208, 367226; 364343 x1 at essence 2, mana 53). Zero Echo/Emerald Blossom essence refusals after the gates; the remaining ones are the empty-pool start, not the essence cause.
- `SELECT COUNT(*) FROM bot_fight_event ... guid=152 AND power2_type=19` -> 223.

## Deaths (reported, not gated)
Run 2: 10 party deaths, Dervis 1, 3 wipes. Run 1: 13 party deaths, Dervis 2, 3 wipes. Item 492: wiped 3x. Wipes unchanged -> belongs to 516/517.

## Left
Wipes persist with full mana/essence (heal efficacy 517, empower 516). Healer starts after an offline level bump must have power1 set (login does not refill).
