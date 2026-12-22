# i1903ha: merge round B continued (Den of Nalorakk, map 2825)

Base `slice/i1903gx` at 86ca3b51555. One smoke party was staged; no party wave.

## Branches, in merge order

| branch | head | holds |
|---|---|---|
| `slice/i1903gq` | 15d00d0ad0c | Soulcoil Barrier, reapplied absorbs, Condensation critical |
| `slice/i1903gw` | 6a04b41b5ee | the gather projection's damage curve, learning, `BURST_GAIN`, summoned creatures; the hold before the run back |
| `slice/i1903gu` | e70dbc2a9bd | the caster escort and `stack_between` (holds gm and gn) |
| `slice/i1903gy` | ff152c0468d | the gather's stand start, the walk back ending at ground, Brewmaster channel, chain spells held |

## Conflicts

| merge | file | settled |
|---|---|---|
| gq | none textual | world migration number `2026_12_21_25` was used by gq (`condensation_critical_shield`) and by gs in the base (`rotten_ground_reach`): gq's is now `2026_12_21_26`, and its line in `i1903gq/boot.check` with it |
| gw | none | - |
| gu | `2026_12_18_01_characters_bot_rotation_generated.sql`, two rows | the rows differ in comments and the Soothe condition: this side held gs's Soothe condition and gq's barrier comment, gu's side the older text. This side is the merged `.dsl` source (`compile_dsl.py --migration`: unchanged, 54 rows) |
| gy | the same file, the Brewmaster (268) row | regenerated from the merged `.dsl` sources: gq's trinket comment and gy's Spinning Crane Kick rules |

No two branches change one decision in contradicting ways, so no change of any branch was left out. No code was written in the merge.
No two migrations of the round share a number (older rounds' files hold reused numbers; `dev-loop.sh` lists them).

## Order in which the dealers are asked (merged tree)

Controller, `BotTargetPlanner` for one party:

1. gn: the share of dealers for a kill-first creature beside the stand's priority enemy is worked out (not yet ordered).
2. gu: escorts. A dealer with its interrupt ready leaves for a standing-off caster; it is taken out of that share. At most 2 away, one dealer stays.
3. Guards, within gn's limit (`MaxGuardShare` 0.5 of the free dealers, one at least). Escorts do not count against it: with casters standing off,
   two escorts and one guard can take all three dealers off the priority enemy.
4. Walking adds, then the boss split, then the focus, where step 1's share is ordered.

Member, per tick: the order is accepted or refused; `UpdateCasterEscort` moves an escort and returns before the gather's wait point and the stand;
the assist takes the ordered target. At the swing and the cast, gs's `BotAI::ReachTarget` comes last: a melee dealer whose victim is out of
reach strikes an enemy beside it that the tank or itself holds (not in a boss fight). It also applies to an escort that has its caster as victim
(within about 14 yd) and is not yet in reach: the `interrupt ... victim` rule of `_kits/kick.dsl` then reads the neighbour, so the escort's
interrupt can be spent on it. Farther out it has no victim from the escort. Not changed here; it is one row of the run's list.

## The stand in `BotPullApproachOrders.cpp` (read as merged)

- `Advance`: the walk back's stand starts when the order arrived, its time ran out, or the puller is within `REGROUP_YD` 8 of the wait point
  (gy; not for a carry gather).
- `Execute`: the stand lane moves the puller first once the pack collapses; else `EndWalkBackAtGround` (gy) ends the walk when lasting ground lies
  on its last yards, before `SecureDrawn` and the walk's waypoints.
- `Stand`: ground under the tank is left first; then the stack point (immobile creature, else a caster standing off, which waits up to 8 s for an open
  escort, gu), `stack_between` for a second immobile creature (gu), compaction, hold.

An earlier stand start (gy) reaches `Stand` sooner; its ground step and gu's escort wait are unchanged by that. No part overrides another.

## Reference test

"The +24 reference's party lives through its first gather" passes. gw changes the test: it drops the override of the Keen-Eyed Striker's spike
(996k), so the party now runs the seed's 1071k, and changes no other input.

## Checks

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903ha` | builds, boots, `running revision ok` at 2e02392d9dc |
| boot: `Missing name`, FATAL | 0, 0 |
| `DBErrors.log` against a boot of 86ca3b51555 on this slice's database | 4662 lines then 4666: 4 more `couldn't load path` lines (map 2444 creatures), no other difference |
| offline tests, `nice -n 19` | 748218 assertions in 645 cases pass |
| `compile_dsl.py --verify-migrations`, `dslcheck.py`, `--check-engine`, `rotation-dsl-tree`, `dslcheck-pool`, `dslcheck-siblings`, `dslview-kits` (the four tree tests with `SRC` = this tree) | pass (`static.txt`) |
| `compile_dsl.py --check-spells` | 13 `no-owner` findings, as on gx |
| `wow-sql-migration check --stack i1903ha` | ok, 0 pending |
| `bot-state-teardown.py --ref slice/i1903ha` | 0 findings |
| `bot-event-log-schema.py --ref slice/i1903ha` | ok (nothing to compare against the merge base with `bots`) |
| `i1903gq/boot.check`, `i1903gw/boot.check`, `i1903gf`, `i1903gp`, `i1903ea/seventeenth-round.check`, `i1918b` | 3/3, 4/4, 4/4, 6/6, 15/15, 5/5 |
| `i1903gl/boot.check` | 8 of 9: line 6 asks 52 failed `Validate` lines, 47 are logged, as on gx |
| `i1903gr/i1903gr.check` | 4 of 6: lines 2 and 3 ask the shorter route (101 rows, none of six spawns); the present route has 107 and 6 |
| `i1903dt/boot.check` | 5 of 6: line 3 asks `other_spike` 1337000, the base has 1268000 |

gu and gy have no `.check` file. Slice `configs/bots.d/bots.conf`: gv's keys with `Bot.Dungeon.KeystoneForces = 1` and `Bot.Dungeon.ForcesLeaveOut = 0`.

## Smoke check (`smoke-key20.stage --suffix ha`, `.bots dungeon gathermax Viadokha 11`; `smoke.py` -> `smoke.txt`)

| asked | seen (seconds from the keystone's route load) |
|---|---|
| the first gather is drawn | `decide` at 25.9: 9 creatures chosen (`reason` `gather_max`, ceiling 17); draw 25.1 s |
| a `stand` row follows `regroup` | `regroup` 39.0, `stand` 42.2 |
| the pack is killed | `outcome` `kill` at 97.9, 0 alive, `tank_min_pct` 87; no death up to 245 s |

No `escort` order row in this window, so gu's rule was not seen at work. The party did not carry `carry off`.

## What round B's party run must show

"Set here" marks a take-back value no branch README gives. Half of the +24 parties run `.bots dungeon carry <tank> off` (gx).

| from | observable | expected | take it back when |
|---|---|---|---|
| go | `Group.gate.use` of 11000478 | in the first minute or so | not used by 120 s (set here) |
| go | `Group.gate.pick` | 11000469, 11000492, 11000458, 11000498 before any urn; 11000453 not before `Group.pull.carry` `gather` (carry on) | an urn before a gather, or 453 before the carry's gather, in most parties (set here) |
| go | after that row | errands for all urns left, no `boss_pull_failed`, the boss pulled with the pack alive | `boss_pull_failed` in a party |
| go | regroup holds | none over 20 s with `gave_up`; `Group.follow.unstick` why `regroup` instead | one over 20 s with `gave_up` |
| go | +24, carry on against off: seconds from pull 12's last death to The Hoardmonger's pull, deaths in the boss fight | on: shorter (run 1 mean 495 s; replayed median saving 65-279 s) | on: parties die sooner at the boss than run 1's (turn the carry off first), or no time saved against off (set here) |
| gj | Harsh Winds 1252825 deaths | 0 (15 in party run 1) | any death under a `regroup` or `run_back` order (set here) |
| gj | Winter's Shroud hits per first Sentinel pull | 0-5 (run 1: 3-33) | 11 or more while the three dealers live (set here) |
| gj | walking parties at the Sentinel within 900 s of The Hoardmonger's death, first pull | reach it (wave 2: 2 of 4) and kill it (4 of 4 placed; 0 of 2 walked) | none reaches it, or melee dealers die on the walk to a core (set here) |
| gj | Raging Squall tornado hits a minute at the Sentinel | under run 1's 4.9; not shown to work | above 4.9 (set here) |
| gj | waits at a hazard area's edge, refused walks past wandering creatures | members reach the shelter in time | a member stands at an edge or a refused walk for 30 s with no hazard due (set here) |
| gr | `Group.forces.reading` | `left_out` 0 in every row; `planned` at or above 729 while nothing is missed | any `left_out` above 0 |
| gr | `Group.forces.plan` | only with `short` above 0; the fetched pack is killed; nothing is fetchable for pulls 23-28 | a fetch with `short` 0, or a wipe on a fetched pack (set here) |
| gr | forces at Nalorakk's death | 729 or more | a key short of forces with a pack it could have fetched (set here) |
| gs | Rotten Ground escapes under 0.15 s (`i1903gs/esc3.py`) | under 10% (was 42-59%) | 40% or more (set here) |
| gs | Rotten Ground ticks a minute of a dealer | below run 50's 1.5-3.6 | above 3.6 (set here) |
| gs | dealer gaps in the clean window (`outreach.py`), `Combat.target.reach` rows | 4-6 s a minute (was 7-10); rows for all three dealers | 7 s or more, or no rows (set here) |
| gs | Outlaw consecutive swings 0.02-0.19 s apart (`swing2.py`) | .2 and more | at .01, as run 50 (set here) |
| gs | Soothe by the Feral at three and more enemies | 0 while the Rogue lives | the enrage stays up because nobody removes it (set here) |
| gs | tank deaths in the first 20 s of a stand (`tdeath.py`) | at most one party in six | more: look first at the tank's escapes with the release margin |
| gq | a covered Soulcoil Barrier use (`i1903gq/rows.py`, `our_uses.py`; the barrier rows need `Bot.Debug.SpellHits = 1`) | barriers at 1.6-3.6 s, five members, none second | a second barrier for a member of the same use (set here) |
| gq | a reapplied absorb (`i1903gq/refresh.py`; Ignore Pain uses the same core sum) | new amount = what was left + one fresh amount | any refresh above that, or Ignore Pain above its cap (set here) |
| gq | spirits of a use whose caster took a creature's spell hit (`i1903gq/channel.py`) | 5 | a use short of spirits after a direct spell hit, caster alive (set here) |
| gq | amount absorbed a use (`our_uses.py`; 1517k at +24, 1506k at +20 in party run 1) | not below party run 1 | under 1300k over the covered uses (set here) |
| gq | Condensation 1300642 (`rows.py`) | 39-49% critical, factor 2.13-2.16, lasts the Surging Totem's 24 s | no critical, or a share outside 25-65% (set here) |
| gw | `decide` rows with a Spirit of Hunger chosen: `proj_summoned` | 1 and more | 0 |
| gw | first gather's `decide` row: `patrols`, when the Spirit patrol then joins | names 11000504 | empty (the smoke party of this merge: empty, 11000504 killed with `in_pack` false) |
| gw | outcome damage in the 20 s after the stand over the projected | 0.8-1.25 by party | outside for most parties |
| gw | `damage_mult`, `aoe_exp` after the first gather | near 2.0 and 0.45 | M at 3.0 or a at 0.2 (the clamps) |
| gw | gathers of 12 and more at +24 (only with no `gathermax`) | at most one death in three | as recorded, 3 of 4: bound the gather at 11 |
| gw | `wipe_hold` after a wipe with all dead, also at route pulls 10-12 | ends within 50 s; `resetting_player_yd` at most 170 | 90 s, or more than 170 |
| gw | deaths on the run back | none to the wiped pack | a creature that woke on the way |
| gu | `controller/order` rows with role `escort` | present; few `missed no_outcome` within a second of `accepted` while the Tender is over 12 yd from the tank | none where a Tender stands off, or most missed that way |
| gu | Tenders at +20 before a party's first death: share in the stack; interrupts outside per 10 s | 60% toward 75%; 0.7 toward 1.7 | no higher than party run 1 (60%, 0.7) (set here) |
| gu | finished Tender casts begun over 12 yd from the tank (party run 1: 62 of 100) | toward 1 in 10 | no lower than 62 of 100 (set here) |
| gu | deaths with an escort order open or just ended | none | any: look at `GO_HEALTH_PCT` (50) and `MAX_WALK_YD` (70) |
| gu | `stand` rows `stack_between` | both Effigies then within 8 yd | one Effigy stays outside (set here) |
| gu | area damage in the stand | no lower | lower than party run 1 (set here) |
| gu + gs | an escorting dealer's Kick, Pummel or Skull Bash | on the ordered caster | spent on a neighbour while the order is open (`Combat.target.reach` rows of that dealer) (set here) |
| gy | first gathers with a `pull.chain` `stand` row within 6 s of `regroup` (`i1903gy/t3.py`) | most parties, none without | 3 of 21 or more without (as before) |
| gy | tank deaths on the way back with Niuzao and Celestial Infusion unpressed (`dt.py`, `press.py`) | none | any |
| gy | swings that land on the tank from the turn back on (`t5.py`) | about a third in every party | 60% or more (the lost stands: 67-73%) (set here) |
| gy | creatures that swing at a member in a first gather (`sw.py`) | 0.5 or fewer | above 1 (set here) |
| gy | Spinning Crane Kick in the walk at 70% health or less; its channel with a brew ready at 35% | none; cut | cast, or channelled through (set here) |
| gy | Restoration Chain Lightning jumping to an enemy outside the fight | none | any (set here) |
