# i1903p: Den of Nalorakk creature melee DamageModifier and BaseAttackTime from the reference (item 1903)

`derive-damage-modifier.py EVENTS.sqlite RUN_ID [--ref-events JSON] [--level 2] [--sql OUT.sql]` re-derives everything; `derivation-table.txt` is its output
on i1903d round 2 run 6 (DamageModifier 1 everywhere), the migration `sql/updates/world/master/2026_12_19_08_world_den_of_nalorakk_melee_damage_modifier.sql`
is its `--sql` output. A new reference: replace `ref-damage-taken-events.json` (same columns) and re-run on a run at DamageModifier 1.

Reference swing size = ability 1 `unmitigatedAmount` / level multiplier ratio 6.52 / 1.20 trash or 1.15 boss; ours = `original + clean` of normal swings.
Attack speed: trash gaps are 2.0 s in both. Avatar of Determination and Sentinel of Winter (BaseAttackTime 0 = 2000) swing every 4.0 s in the reference,
The Hoardmonger every 1.0 s: BaseAttackTime 4000/4000/1000, DamageModifier = ratio x 2000 / BaseAttackTime (the swing scales with BaseAttackTime).
Nalorakk: 7 reference swings, gaps cast-bound (10 s mode), left at 2000. Frostfang / Thornclaw / Yearling gap modes (6.5, 0.4, 1.2) are several mobs on one tank: 2000 kept.

(Superseded by round 2 below.) DamageModifier was written on DifficultyID 0 rows: the Den creatures have no row at 23 or 8 (the fallback chain Mythic Keystone -> Mythic -> ... -> 0 reaches 0), and a copied
row would carry ContentTuningID 3906 and replace the map difficulty's tuning (`ApplyLevelScaling`). Normal/Heroic therefore get the value too (no evidence for them; the dungeon is run on Mythic/keystone).

## Result (after, run_id 2; ref/ours column of after-run2.txt inverted = ours/ref)
Only creatures in the staged windows have samples: Curious Yearling ours/ref 1.01, Earthwhisper Tender 1.01, Keen-Eyed Striker 1.04, Thornclaw Gatherer 0.99,
Spirit of Hunger 0.89, Territorial Matriarch 0.85, Nalorakk 0.81 (14 vs 7 swings), Loa Speaker Nanea 0.54 (family value 2.68 used: only 3 reference swings; own would be 4.76).
Hoardmonger, Avatar of Determination, Sentinel of Winter, Frigid Mauler, Frostfang, Glacial Revenant, Terra Rumbler, Grizzled Warbringer, Totemcaller, Saberfang, Stormbound Mystic
were not fought in these windows (unmeasured after). Nanea is the one outside 0.75-1.33.
Nalorakk x3 (guide 3209 reference `encounter-N.txt/.json`): kills 82.8 / 82.7 / 88.2 s (i1903g round 1, before: 125-150 s, other builds in between, not comparable), no deaths,
tank damage taken 3.40M / 3.20M / 2.80M (1.68M / 1.41M / 1.47M absorbed). +2 entrance parties A,B (~6 min window): no deaths.

## Next
- Check Hoardmonger/Avatar/Sentinel (BaseAttackTime change) and Frigid Mauler in a run that reaches them; Nanea's own ratio if more reference swings exist.
- A lower-key reference: re-run the script, regenerate the migration (ids 2026_12_19_08).

## Round 2: scoped to Mythic (23) and Mythic Keystone (8)
The migration now inserts own rows for DifficultyID 23 and 8 (copied from the 0 row, DamageModifier overridden, ContentTuningID 0) and restores the 0 rows to DamageModifier 1 and
BaseAttackTime 0. `Creature::ApplyLevelScaling` (Creature.cpp, `if (!contentTuningId && !IsCritter())`) takes the map difficulty's tuning when the row's is 0, the same tuning a creature
without an own row gets today (map 2825: Mythic 3025, Keystone 1279). BaseAttackTime is unchanged (2.0 s); Avatar / Sentinel / Hoardmonger carry DamageModifier x (reference interval / 2000 ms).
Check (run_id 5, `den-nalorakk-mythic-normal.stage`, `round2/enc4` Normal, `round2/enc5` Mythic): Mythic Nalorakk max health 17690500 (same as i1903g encounter 2), melee 5 hits 1194381 total (before 1179223, 5 hits);
Normal Nalorakk max health 7563630, melee max hit 12679 at DamageModifier 1. Raw: RAW-WINDOWS.md.
