# i1903k: Den of Nalorakk +2 abilities that never hit, oversized hits, health outliers (item 1903)

Base: bots b697fff8bb9. Method: `hit-table.py EVENTS RUN_ID` (this directory) - per spell, our damage per hit
against the reference +24 (`docs/reference/wcl/12825-dungeon-mythic-plus-den-of-nalorakk.json`, run 26582959)
converted to +2 (`ChallengeModeRun::GetLevelMultiplier` ratio 6.52, Tyrannical 1.15 on bosses, Fortified 1.20 on trash).

Tables: `table-before-run6.txt` (i1903d round 2, run_id 6), `table-after-run3.txt` (this slice, parties a/b, first
build), `table-after-run5.txt` (parties c/d, final scripts). Checks: `fixes-run3.check` (run 3 boot log, archived),
`fixes.check` (run 5 boot: PASS 2/2).

## Measurement correction

The task's per-hit formula `damage + absorbed + staggered` counts the Brewmaster's staggered part twice: our
`absorbed` already holds it (`staggered <= absorbed` on every row; a Forceful Slam row: damage 115572, absorbed 392037,
staggered 392037), and Warcraft Logs books it in `absorbed` too (Feast of Misery tick on the Brewmaster
`29890 +206491abs`, the other four 227-236k). `hit-table.py` uses `damage + absorbed`. With that, most lines move
from 1.29 to ~1.0-1.2 (Hearty Bellow 0.97, Ravenous Bellow 1.01, Razor Dive 1.02, Primal Echo 1.12, Glacial Torment 1.16).

## Never hit (defect 1)

| spell | caster (reference) | ours before | cause | change | after (ours / ref@+2, ratio) |
|---|---|---|---|---|---|
| Rumbling Ward 1296519 | Terra Rumbler, 16 casts of 1296518 | 0 hits | 1296518's absorb effect has 0 points; `Unit::CalcAbsorbResist` removes a 0-amount absorb aura at the first hit, periodic pulse with it | AuraScript `spell_den_of_nalorakk_rumbling_ward`: shield = 20% of max health. Reference: every one of 16 casts absorbed exactly 4,889,791 (`wcl-ref events --ability 1296518`) | shield 624,651 at +2 = 4,889,791 / 6.52 / 1.20; 110 hits, 20,471 / 17,166 = 1.19 |
| Feast of Misery 1238725 | Spirit of Hunger 1238687, 4 casts, all 5 players | 0 hits (11 casts begun) | the aura ticks (logged, caster alive) but the default periodic trigger lands no 1238725 | `spell_den_of_nalorakk_feast_of_misery` (+aura): the Spirit casts the leech each tick | 281 hits, 34,456 / 33,029 = 1.04 |
| Spoiled Supplies 1234734, Toxic Spores 1234846 | The Hoardmonger 1234233 at 31.5 s then every 40.5 s | 0 hits | energy only ticked while the boss was not casting or walking to a pile: never 100 before the 44-52 s kill | energy by time from 28 at the pull (first cast 28.8 s); a full bar casts it during a pile walk too | run 3 (before the pile-walk change): first cast 40.6 s after the pull; Spoiled Supplies 5 hits 90,498 / 69,923 = 1.29; Toxic Spores 1 hit 19,111 / 22,929 = 0.83 |
| Frozen Tempest 1235658 | Sentinel of Winter 1235656, first at 53 s | 0 hits | not reached: our Sentinel dies in 47-53 s, the channel starts at 50 s (both i1903d casts `spell failed 1235656` with the boss at 0.4%/0.07% health) | none | - |
| Blizzard's Wrath 1236289 | Sentinel of Winter on the player standing in the arena's blizzard (tank 4/6), ~21 s into each 62 s cycle, removed after 0.3-3.6 s | 0 hits, unscripted | position aura (spell text: players standing within the blizzard around the arena) | none: needs the arena edge (see Next) | - |
| Echo of Nalorakk 1242953 | Echo of Nalorakk, 7 hits | 0 hits | 1242953 is the summon spell; our Echo's damage is Spectral Slash 1255577 (items i1903g/j) | none | - |
| Melee 1311572 | Grizzled Warbringer, tank only | 0 hits | the Warbringer's auto attack; ours lands as spell 0 | none | 37,369 / 19,922 = 1.88 per hit (tank melee, see below) |

## Hit size (defect 2)

`table-before-run6.txt` with `damage + absorbed`, tank (Brewmaster) / other split:

| spell | school | ratio | reading |
|---|---|---|---|
| Overwhelming Onslaught 1297793 | physical | 1.88 | barrier-reduced hits 32-47k = ref 42.4k (1.0); unreduced 158-235k are the members outside Zul'jarra's barrier (party f) |
| Forceful Slam 1297797 | physical, bp 80 | 3.58 (tank 517k, two non-tanks 397-417k) | the hit matches 80/32.5 x our unreduced Onslaught; retail per base point 1.7k vs Nalorakk's magic 6.4k (Echoing Maul 1.29, Echoing Fury 1.18) |
| Shoot 1246847 | physical, bp 20 | 3.72 | retail 1.77k per point vs our 6.7k |
| Pulverize 1240280, Shattering Frostspike 1235795 | physical | 2.49 / 2.42 | 1 reference hit each |
| Frostbite 1265400 | frost | 1.88 | mostly on the tank |
| Earthquake 1247366 | nature | 1.37 | |
| Glacial Torment 1235549 | frost | 1.16 | in band |

Physical direct hits from four casters are 2.4-3.7x while magic hits from the same casters are 1.0-1.3x and the
Hoardmonger's physical bellows are 1.0: not a script override (none in the Nalorakk script) nor a hotfix (the hotfix
spell_effect row of 1297793 holds 32.5 = DB2). Not changed here (see Next).

## Health (defect 3)

Per killed unit, reference damage done / units at +2 against our damage to kill (run 6): trash baseline 0.47-0.50
(Thornclaw Gatherer 0.47, Frostfang 0.50), Territorial Matriarch 0.49 (in line with the baseline here), Terra Rumbler
1.30 (2.7x the baseline), Glacial Tomb 3.34 (7x).

- Terra Rumbler: the reference total includes 16 x 4,889,791 absorbed by Rumbling Ward; without it 24.5M per unit at
  +24 = our 3,123,258 x 6.52 x 1.20. The health is right; the missing shield was the gap.
- Glacial Tomb 246591: the trapped player summons it, so `TempSummon::InitStats` scaled it with the player's content
  tuning (none): 35,371. `npc_den_of_nalorakk_glacial_tomb::IsSummonedBy` re-runs `SelectLevel` (map difficulty tuning
  1279): `max health 37846 -> 173514` at +2 (reference ~126-198k per killed tomb at +2).

## Runs

- run_id 3 (parties a/b, first build): party a wiped at the Spirit of Hunger / Territorial Matriarch pull (elapsed 220-237 s,
  before Feast of Misery dealt damage); party b killed The Hoardmonger (52.8 s), the Terra Rumblers and the Avatar of
  Determination, stopped by the deploy of the second build.
- run_id 5 (parties c/d, final scripts): both parties wiped at the same pull (Territorial Matriarch melee on non-tanks,
  Feast of Misery 195-280k per member in the last 8 s, tank chased 201 yd) and stayed dead.

## Next

- The Spirit of Hunger / Territorial Matriarch pull wipes the party (3 of 4 parties, 1 of them before Feast of Misery hit
  anyone): the Matriarch melees non-tanks after the tank chases a runner 201 yd (`fight_walk ... why chase yd 201.3`).
  Needs its own sub-item before a timed +2.
- The Hoardmonger's pile-walk Spoiled Supplies change is built but no run reached the boss with it (run 5 wiped first).
- Physical direct hits 2.4-3.7x (Forceful Slam, Shoot, Pulverize, Shattering Frostspike) against magic 1.0-1.3x from the
  same casters: compare player armor (our Brewmaster 1046-1163 armor, 23-29% melee reduction) and
  `Unit::CalcArmorReducedDamage` for creature spells against the reference.
- Blizzard's Wrath: the arena's edge (the areatrigger or the radius the blizzard covers) from the reference positions,
  then an areatrigger/instance check that applies 1236289 to a player outside it.
