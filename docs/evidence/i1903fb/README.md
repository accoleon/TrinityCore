# i1903fb: what the bots learned about an enemy spell's damage, right at every keystone level (item 1903)

Offline run on `slice/i1903ey` 395994a4c0f merged with `slice/i1903ea` 70b270e0053. No party was staged. Reference: Rq8vjW6TXLaMwYPA#1 (+24).

## Fault

`characters.bot_enemy_spell_damage` is keyed by creature, spell and difficulty; every keystone level is difficulty 8. The amount was stored as it landed. A +2 hit is
1/7.5 of a +24 hit of a boss (level 1.07 against 6.98, Tyrannical 1.15), so the first pulls after a change of level planned with a wrong amount, until about 20 hits replaced it.
`BotHealPredict::_swings` (landed swings per creature, in memory) had the same fault inside one server run.

## Writers

| where | what | average |
|---|---|---|
| `Unit::DealDamage` to `BotHealPredict::OnEnemySpellHit` | `avg_damage`: one direct spell hit on a player | plain mean over the first 20 hits, then each new hit weighs 1/20 |
| `Unit::DealDamage`, `AuraEffect` periodic ticks to `OnEnemyDamage`, `CloseInstance` | `avg_cast_damage`: all hits of one cast on one victim (ticks to the aura's spell, triggered hits to the cast that triggered them, a swing to spell 0) | the same over casts |
| `OnEnemyDamage` | `_swings`: landed swings per tank or other | plain mean, in memory |
| `FlushLearned`, `LoadLearned` | the table, every 60 s and at shutdown; at boot | - |

The amount is after the victim's armor, Versatility, area avoidance, damage taken auras and block, critical hits in, before absorbs (Stagger is one). A hit absorbed in full returns from
`DealDamage` before the writer and is not learned.

## Readers (all expect a hit before absorbs, after the member's own reductions)

| reader | reads | used for |
|---|---|---|
| `EstimateHitDamage` (`BotRotationMgrHealProject.cpp`) | per hit, else the spell data | heal projection, cast bars, hostile ticks, `SpellDataDamage`, declared casts, timeline |
| `LearnedCastTotal` (same file) | per cast, only whether it is above 0 | which boss casts are predicted |
| `LogPredictedCast` (same file) | per hit | the `enemy_timer` event |
| `fillTargets` (`BotRotationMgrTimelineBuild.cpp`) | per cast | the timeline: deadly projection, kicks, personal defensives, externals |
| melee stream (same file) | per cast of spell 0, `_swings` | the same |
| `CollectUpcoming` (`BotRotationMgrCooldownOrders.cpp`) | per cast and per hit | the weight of a raid damage window |
| `PlannedAreaHits` (`BotRotationMgrResourceOrders.cpp`) | per cast, else per hit | defensive orders |

`BotGatherCapacity` does not read the table: it has its own rows per key level (`bot_gather_incoming`), scaled between levels by `GetLevelMultiplier`. `NoteIncoming` still gets the
amount as dealt. `BotBossTimeline` reads no learned damage. No file of i1903eu, i1903ev or i1903es was changed for its numbers.

## What changes the damage of one creature's spell inside one difficulty

| cause | in the stored value before | now |
|---|---|---|
| keystone level, Fortified, Tyrannical | yes | taken out |
| Xal'atath's Gift on the creature (Pulsar, Ascendant, Voidbound, Devour: up to +50%) | yes | taken out |
| level scaling of the creature | yes | yes (one level in a keystone) |
| other damage auras on the caster (Mother's Wrath, Bestial Wrath, a tank's damage-done debuff) | yes | yes |
| the victim's reductions, critical hits | yes | yes |

## The factor

`ChallengeModeRun::GetDamageFactor(caster)` reads the auras that apply it: effect 1 of Challenger's Might 206150, which `ChallengeModeRun::ApplyScaling` writes (level x affix, with
`IsUnaffectedByKeystoneAffixes` and boss minions already decided there), times the Gifts. It is 1 outside a keystone. A totem takes its owner's, as `SpellDamageBonusDone` does.
`BotLearnedDamage` holds a value as `Total` (at factor 1) and `Scaled` (the part that grows); a read is `Total + Scaled x (factor - 1)`.

A hit does not follow the factor (`ChallengeModeRun::IsDamageScaled`) when it is a share of the target's health, an amount a script sets on a spell with no damage effect, or a spell with
`SPELL_ATTR3_IGNORE_CASTER_MODIFIERS` or `SPELL_ATTR6_IGNORE_CASTER_DAMAGE_MODIFIERS`. No ability in the table below is one. A spell that mixes both kinds in one hit counts as following.
A dead creature's hit in a keystone is not learned: Challenger's Might goes with its death, so the hit's factor cannot be read. (A damage over time effect also ticks without the factor after its caster
died, since the core computes each tick from the caster's auras. Not changed, not compared with retail.)

## Stored rows

`2026_12_21_06_characters_bot_enemy_spell_damage_keystone.sql` drops the difficulty 8 rows and adds `avg_scaled` and `avg_cast_scaled` in one guarded step: no column told at which level a row was learned.
A second run drops nothing (`migration-twice.txt`). Other difficulties keep their rows; their factor is 1, so the new columns' 0 is never used.
Until a spell is learned again the party uses the estimate from spell data. That is 0 for a cast whose damage a script, an area trigger or a trigger effect deals: Feast of Misery 1238687, Glacial Tomb 1241463,
Cryo Surge 1239860, Razor Dive 1238440, Harsh Winter 1309947. Those stay unseen until they first land, as on a new database.

A rollback to an older worldserver after this lands writes difficulty 8 amounts as dealt again, and the migration would not drop them a second time.

## Estimate from spell data at +24 against the logged hits

`estimate-ratio.md`: every ability of the three bosses the reference was hit by, and the ten most damaging trash spells. `estimate_ratio.py RETAIL.json OURS.json 0.2` on the inputs of `../i1903ee/RAW-WINDOWS.md`.

- Against the hit before reductions the estimate was right: 0.99-1.11, mostly 1.05, which is the party's own 0.952 debuff on the creature.
- Against the landed hit, which is what a learned value holds, it was 1.21-2.17 (7.3-8.2 for Overwhelming Onslaught before its declared barrier share). **Cause: the estimate left out the member's own reductions**, all but armor on weapon damage.
  `DamageTakenBy` now applies the core's damage taken modifiers, area avoidance and armor to a hit and to a tick.
- After: 0.96-1.33 by calculation, except four rows. Echoing Maul 1.42, Ravenous Bellow's hit 1.63 and Spectral Slash 1.65 are 1.02-1.18 against the 90th percentile of the same hits: the reference meets
  most of them with a defensive, which the estimate counts only while it stands. Frostbite on others 1.48 is one hit; on the tank it is 1.16 over 44.
- Overwhelming Onslaught: while Zul'jarra's barrier 1261781 stands on the member, `DamageTakenBy` counts it, so the script's declared share is left out then (`ScriptShareLeft`).

The "after" column is calculated: the share our bots keep comes from our archived hits, not from the new function running.

## Changes that reach other content

`DamageTakenBy` lowers every estimate by what the member takes less, about a quarter in this party, wherever a spell is not learned. Defensives, externals and raid cooldowns that were ordered on an unreduced estimate are ordered on a smaller one.

## Checks

| check | result |
|---|---|
| build and boot at 92b32f79bd3 | clean, running revision equals the head |
| `docker exec -u 1000 wow-i1903fb-builder bash /src/tests/run-offline-tests.sh /build/offline-tests` | 719578 assertions in 431 cases pass |
| new cases, `tests "[BotLearnedDamage]"` | 23 assertions in 5 cases: +2 to +24 and back, damage that does not follow the factor, a cast with both kinds, an average over several levels, which damage follows |
| `wow-sql-migration check` | ok, 358 of 358 characters files applied |
| the migration twice, in a scratch schema | `migration-twice.txt` |
| DBErrors.log against this slice's boot of the merge | no new line |
| failed `Validate()` | 53, as at the merge |

## What this cannot show

- No creature hit a bot on this build. `GetDamageFactor` and `IsDamageScaled` on live auras, `DamageTakenBy` and `ScriptShareLeft` are checked by build and by reading, not by a test; the arithmetic and the rules they use have tests.
- `PeriodicTriggerHit` reads the triggered spell at DIFFICULTY_NONE. The dungeon's triggered spells have one row for all difficulties; a raid spell whose points differ would be estimated wrong.

## Numbers for one combined party run

`DB` is the run's telemetry database.

| check | command | expected |
|---|---|---|
| one stored value per level | `observe <slice> db "SELECT entry, spell_id, avg_damage, avg_scaled, hits FROM bot_enemy_spell_damage WHERE difficulty=8 AND hits>=5"` after a +2 and again after a +24 run | `avg_damage` equal within 15% at both levels; about 0.75 x base points x 9698 (Feast of Misery 1238725: 29k) |
| every spell of the dungeon follows the factor | the same rows | `avg_scaled` = `avg_damage` |
| learned per cast | `sqlite3 DB "select json_extract(payload,'$.spell'), avg(json_extract(payload,'$.total')), avg(json_extract(payload,'$.avg_cast_damage')) from event where type='learn_cast' group by 1"` | total / avg_cast_damage = 6.98 x 1.2 = 8.4 for trash, 8.0 for bosses at +24 (more under a Gift) |
| estimate against store | `sqlite3 DB "select json_extract(payload,'$.spell'), json_extract(payload,'$.victims') from event where type='enemy_timer'"` | `SpellInfo estimate` / `avg` 0.75-1.33 with no defensive standing |
