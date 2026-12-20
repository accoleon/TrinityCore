# i1903f - Den of Nalorakk trash abilities missing against the Mythic+ reference (item 1903)

Reference: run 26582959 (Warcraft Logs Rq8vjW6TXLaMwYPA#1, +24), `tools/wcl-ref/wcl-ref events 12825 --difficulty m+
--ref 'Rq8vjW6TXLaMwYPA#1' --ability ...`, and docs/reference/den-of-nalorakk-behavior.md (30 Mythic+ fights, min/median/p90).
Times are seconds from the creature's engage.

## Behavior spec, retail vs ours

| creature | ability | retail | ours before | ours after |
|---|---|---|---|---|
| Loa Speaker Nanea 244889 | Lightning Bolt 1290205 (2.5 s, interruptible) | begins at 0 s, then between her other casts: begin-to-begin 7.3 s median (2.5-9.7), 14 begun / 2 completed (bots interrupt); random player (89% not the tank) | none (melee only) | C++: 0 s, then 6-8.5 s, random player, waits while she casts |
| | Earthquake 1296722 (4 s) | first 6.2 s (doc 6.1/6.9/7.2), every 15.8 s (15.3/15.8/16.2); 2 random players each get Earthquake 1247366: areatrigger 38933 (30 s) giving Earthquake 1247367 (periodic Nature, screen effect) inside | none | C++: 6-7 s, every 15.8 s; spell_den_of_nalorakk_earthquake picks 2 players; at_den_of_nalorakk_earthquake (areatrigger 38933, 6 yd, custom create properties) |
| | Volatile Totem 1309925 (3 s) | first 13.5 s (doc 12.1/13.3/14.7), every 31.0 s (doc 28.7/31.6/32.9); 3 Volatile Totems 272074 per cast (9 for 3 casts), each pulsing Volatile Flames 1309931 at every player every 2.5 s (periodic 1309932 has no trigger spell in its data) | none | C++: 12.5-14.5 s, every 29-33 s; spell_den_of_nalorakk_volatile_totem casts summon 1309924 at 3 points 8-14 yd round her; npc_den_of_nalorakk_volatile_totem (rooted, 1309932 on summon); spell_den_of_nalorakk_volatile_flames sends 1309931 each tick |
| | Gravely Wounded 1251027, Heal 1264753 | at 0.0-0.3% health (97 s into the trial): dummy aura 10.5 s and a 100% heal: she is beaten, not killed (the trial's end) | she dies; the death passed the trial | DamageTaken stops at 1 health, casts both, turns immune to players, passes the trial (TRIAL_PASSED), removes Gravely Wounded after 10.5 s |
| Snow Orb Stalker 251189 | Create Bonfire 1253083 | once, 1.4 s after Sentinel of Winter dies (the snow pyre): not Nanea's | - | unchanged |
| Bonded Beasttamer 245145 | Reposition 1266207 (jump beside a target, then Shoot 1246847) | first 0.0/26.6/41.3 s, every 20.3/26.7/70.4 s; in run 26582959 3 times outside the boss pulls, 13 inside Nalorakk's | none | SmartAI id 2: first 20-33 s, every 22-31 s, random player |
| Thornclaw Gatherer 241813 | Rotten Supplies 1297699 / Rotten Ground 1297701 | the source of the 150+ Rotten Ground ticks: Rotten Supplies hits (106) and the Rotten Ground puddle aura (176 applications) on players, 28-616 s | no AI, no areatrigger | not done here (no staged check reaches them); spec for a follow-up |
| Avatar of Determination 241869 | Glacial Tomb 1241463 -> 1241464 -> summon 1241468 (Glacial Tomb 246591 per player) | 8 casts, first 680 s; 36 tombs (23 killed per the task) | SmartAI + C++ chain (2026_12_02_05) | unchanged; see Results |
| Ruthless Totemcaller 245143 | Magma Totem 1246820 (summon 248666, SummonProperties 5066: UseSummonerFaction) | 2 casters, each every ~15.8 s from 0 s; 10 casts in a 97 s pull | SmartAI 0-9 s, 15-16 s | unchanged: the totem spawns and is killed (Results) |

## Results (slice i1903f, Mythic DifficultyID 23, reference-gear party)

- `cleared 3207,3208` (the task's staging at Nanea) kills the arena Loa Speaker Nanea and the Ruthless Totemcaller pack as
  path trash (den-nanea-A.stage.out: `244889 Loa Speaker Nanea`, `245143 Ruthless Totemcaller x2`, `245145 Bonded Beasttamer
  x1`; trial state 3 at once). The check therefore stages `cleared 3207` (den-from-sentinel.stage): the run plays Sentinel
  of Winter, the Totemcaller pack and Nanea's trial organically. Copies D and E ran on the final build; copy B on the build
  before the Volatile Flames log line.
- `observe i1903f check den-trash.check`: see the run report for the table.
- Nanea's trial lasts 28-30 s on Mythic with this gear (retail +24: 97 s), so each ability's interval is measured only
  where it repeats inside the pull.

### Nanea's trial, final build (copies D and E, Server.log `begins <spell> at <ms> into the trial`)

| ability | retail | D | E | ratio D / E |
|---|---|---|---|---|
| Lightning Bolt first | 0 s | 0 s | 0 s (result 118), next 6.2 s | - |
| Lightning Bolt begin-to-begin | 7.3 s median | 10.5, 7.7, 8.4 (median 8.4) | 9.4 | 1.15 / 1.28 |
| Earthquake first | 6.2 s | 6.49 s | 7.82 s | 1.05 / 1.26 |
| Earthquake interval | 15.8 s | 15.81 s | (one cast) | 1.00 / - |
| Volatile Totem first | 13.5 s | 13.86 s | 12.55 s | 1.03 / 0.93 |
| Volatile Totem interval | 31.0 s | (one cast, trial 28-30 s) | (one cast) | - |
| totems | 3 per cast, all killed | 3 summoned, 3 killed | 3 summoned, 3 killed | - |
| beaten | Gravely Wounded + Heal | yes, trial state 3 | yes, trial state 3 | - |

Damage the bots took (bots-events, all copies): Earthquake 1247366 38 hits / 3.0M, Earthquake 1247367 145 ticks / 15.7M
(retail 13 hits / 7.1M in one 97 s trial: the bots stand in the patches), Volatile Flames 1309931 20 hits / 0.53M,
Lightning Bolt 1290205 2 hits.

### Totemcaller pack (copies B, D, E)

Each Ruthless Totemcaller lives 7-10 s and the Bonded Beasttamer 12-16 s (retail +24 pull: 97 s). Magma Totem 1246820:
3 casts, 3 Magma Totems 248666 spawned and all 3 killed (bots-events damage done: 248666 3 hits, 3 killed); Searing Magma
1246821 cast once (copy B), the D/E totems died first. Reposition: not reached (first cast 20-33 s, the Beasttamer dies by
16 s). Retail's "12 Magma Totem kills" comes from a 97 s pull with 2 callers at 15.8 s; ours spawn at the same rate while
the callers live.

### Glacial Tomb

Copy F (den-full-run.stage, from the entrance) was at The Hoardmonger's offerings (2/6) when the run's budget ended: no
Avatar of Determination pull, so the Glacial Tomb chain is not measured here.
