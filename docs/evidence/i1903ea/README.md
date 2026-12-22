# i1903ea: the combined Den of Nalorakk tree, offline and boot checks (item 1903)

Base: bots 75e66390504. No party is staged here: nothing below measures a fight. Slice `i1903ea`, pool of 45 bots.

## Branches, in merge order

| branch | source head | what it holds |
|---|---|---|
| `slice/i1903dq` | be14a8fa265 | Restoration endangered-member rows, `dispellable_dot` gate |
| `slice/i1903dt` | a216d046456 | gather projection, `BotOfferingOrders`, patrol joins |
| `slice/i1903dw` | 07231c5011e | Nalorakk script, `from_centre` creature reach, hazard walks |
| `slice/i1903dv` | 8b986af5f35 | Sentinel of Winter script, Harsh Winter, soak orders |
| `slice/i1903du` | 665f8d4d8ae | cooldown plan, defensive hold, `.bots atboss` target boss (with the i1903dj commits) |
| `slice/i1903ds` | 0c242d5a488 | Feral and Brewmaster talents and rows (with the two i1903bd commits); its generated rotation SQL commit 91e619ea9f0 is left out |
| `slice/i1903dp` | d4f531abf7c | Restoration Shaman passives, totems, critical healing bonus |
| `slice/i1903dx` | 65e348ee9e6 | creatures between The Hoardmonger and Nalorakk (SQL and guide) |
| `slice/i1918a` | 0c2ed9d0c1a | first gather, between-pull readiness and the pre-pull phase in the controller lane `BotPrepOrders` |
| `slice/i1918b` | 7944553130f | shelter in the controller lane `BotShelterOrders`, Harsh Winds, Pulverize (with `slice/i1903dv`) |

`slice/i1918a` and `slice/i1918b` are merged on top of the eight; the two fixes of "Fixes on the combined tree" lie between them.

Merged after those, in this order (section "Third round"):

| branch | source head | what it holds |
|---|---|---|
| `slice/i1903dr` | 32d0249a0c0 | Arms and Outlaw spells, resources, rows |
| `slice/i1903dy` | 6902cfcab71 | defensive claims to the last tick and per school, a creature's magic spell does not miss, healer trinket ahead of a party-wide hit |
| `slice/i1903ec` | 8698be7b8cd | partial last tick of periodic effects, the running period kept at a refresh |
| `slice/i1903eb` | 8240506e853 | Avoidance, Soulcoiler Ritual Vessel, group poison cure, `raid_damage_ms` |
| `slice/i1903ed` | 7fd5c2f8b21 | Bloodlust by a schedule, `potion_waits_for_lust` |

Merged after those, in this order (section "Fifth round"):

| branch | source head | what it holds |
|---|---|---|
| `slice/i1903eh` | aae4ca6e64a | kick lane by cast cost, `Unit::IsCastingDisabledFor`, Arms Spell Reflection ahead of a large hit |
| `slice/i1903ej` | ef3508dda6c | Bladestorm length and triggered hits, Rage per swing, Mortal Strike in a pack |
| `slice/i1903ei` | 3d10a5a533b | Stagger, health leech, player level, creature miss chance, weapon oils, converted set pieces |

`slice/i1903eg` is not merged here.

Merged after those, in this order (section "Sixth round"):

| branch | source head | what it holds |
|---|---|---|
| `slice/i1903el` | 363e4bc1d3a | talent audit: aura type 269, procs limited to their source, Recuperator, Thousand Cuts, rune healing, Heart of the Wild, Fluid Form |
| `slice/i1903ek` | 48d47cb07be | boss damage: Unseen Slash, Empty Barrel only from Brews, Feral Prowl rows, Outlaw and Brewmaster rows |
| `slice/i1903en` | 2b8c587285f | healer reach to members, no inner band to a boss, a link's object used in a combat elsewhere |
| `slice/i1903em` | f201aaa5c26 | Starvation Effigies: kill-first creatures away from the stack, Insatiable Hunger timers, `CalcRadius` |
| `slice/i1903eo` | cd802626c4a | after The Hoardmonger: one member fetches the boon, shelter leave, Nanea, countdown on Nalorakk |

Merged after those, in this order (section "Fourth round"):

| branch | source head | what it holds |
|---|---|---|
| `slice/i1918c` | 011766227ae | dungeon gates in the controller lane `BotGateOrders` |
| `slice/i1903ee` | ea944e757d1 | creature swing and hit sizes, affixes of boss minions |
| `slice/i1903ef` | 55eadb6ca41 | Restoration preparation ahead of a party-wide hit, gate `party_hit_ms`, dispel order by health stacks |

Merged after those, in this order (section "Seventh round"):

| branch | source head | what it holds |
|---|---|---|
| `slice/i1903ep` (with i1903eg and i1903eo) | 0ae53a0c0f6 | the offerings shared out among the members; `Bot.Dungeon.WalkOnLeftoverSeconds` and the other time-out-of-combat rules of eg |
| `slice/i1903eq` | 8e99857c374 | Leech in pulses, Vital Flame from the monk's own spells, Oxen Fortitude, Touch of Death empties Stagger |
| `slice/i1903et` | e11e8dcebd4 | `Group.run` rows `keystone_complete`, `keystone_forces`, `keystone_penalty` |
| `slice/i1918d` | 42993cb8590 | the nav-link crossing is the controller's lane `BotCrossOrders` |

Merged after those, in this order (section "Eighth round"):

| branch | source head | what it holds |
|---|---|---|
| `slice/i1903er` | 86130acba8a | haste shortens auras and ability channels with `SPELL_ATTR8_HASTE_AFFECTS_DURATION` (its own changes over e7367d8f212) |
| `slice/i1903ew` | dd3051e1077 | a lethal first raid damage window takes a raid cooldown; the Feral potion waits for the planned raid haste |
| `slice/i1903ey` | 395994a4c0f | Sentinel of Winter and Nalorakk ability tables: window weights from spell data and declared casts, escape in time, Feral Bear Form ahead of a lethal hit |

## Conflicts and how they are settled

| point | settled |
|---|---|
| `2026_12_18_01` rotation SQL: textual conflict (du) | regenerated with `compile_dsl.py --migration` from the combined `.dsl` files; `--verify-migrations` carries all 54 rows |
| `2026_12_18_02` encounter-guide SQL: textual conflict (dv and dx) | compiled from the combined guide (below) |
| `2026_12_21_02_characters_*` in dt and dv | dt keeps it; dv's guide SQL is `2026_12_21_04_characters_bot_dungeon_guide_den_sentinel.sql` |
| `2026_12_21_06_world_*` in dv, ds, dp, dx | dv `..._07_world_den_sentinel_rimeshatter.sql`, ds `..._08_world_feral_brewmaster_talent_scripts.sql`, dp `..._09_world_resto_shaman_passives.sql`, dx `..._10_world_den_of_nalorakk_second_stretch.sql`; the branches' check files name the new ids. `06` is unused: a later branch with a `06` file still takes a fresh id from the tool |
| `bot_hazard_creature_reach` 244696 | dw's table has `from_centre`: the row is reach 2.5 (plus the player's combat reach 1.5), `from_centre` 1, `still_only` 0; dv's `boot.check` reads that. dw's `2026_11_28_02` drops and recreates the table: a later change to that file alone would re-apply it and lose the 244696 row (`2026_12_21_03` would not re-run) |
| `bot_boss_event_cast` SQL | regenerated from the combined scripts: no difference from the auto-merge |
| `103_feral.dsl` (du and ds) | auto-merged; du's `defensive_held` rows and ds's cooldown, trinket, potion and Primal Wrath rows are both there; ds's removal of the `_shared/trinkets.dsl` include stands |
| `dsl_vocab.py`, `BotRotationMgr.cpp` | both `dispellable_dot` (dq) and `defensive_held` (du) |
| `Unit.cpp` (dt self-heal hook, dp critical healing bonus) | both, different functions |
| `BotCooldownPlanner.cpp` `PlanSequence` | the per-take loop is re-indented in its own commit (`git diff -w` empty) |
| stage files for the boss checks | du's `atboss-sentinel.stage` and `atboss-nalorakk.stage` replace `../i1903dv/sentinel-*.stage` and `../i1903dw/den-nalorakk-mythic-nine.stage` |
| route pull numbers (dx changes 16, 18, 26-28) | route pulls 1-15 are the same rows as dt's `route.tsv`, which is all its readers select; du's stage files and `.bots atboss` name bosses, not pull numbers. `route.tsv`'s rows past 15 are the old ones |

## Conflicts of `slice/i1918a` and `slice/i1918b`

| point | settled |
|---|---|
| `BotDungeonMgr.h` friends (both merges) | `BotOfferingOrders`, `BotPrepOrders` and `BotShelterOrders` are all friends |
| `BotDungeonMgr.h` declarations (i1918b) | each side still declared what the other lane removed (party hold and conjure; shelter): both blocks are dropped |
| `BotDungeonMgrHold.cpp` (i1918b) | stays as i1918a left it; i1918b's one change is in `BotPrepOrdersHold.cpp`: the `GatherBoundMs` call of `GatherHolds` asks `BotShelterOrders::Active(bot)` where it read `run.Shelter.ShelterActive` |
| `BotOrderBoard.h/.cpp`, `BotOrderEmit.cpp`, `BotInstanceController.h/.cpp`, `BotInstanceControllerChat.cpp` | both lanes: order kinds `Prep` and `Shelter`, both field structs, both plan ticks, neither kind makes a bot busy |
| `BotHazardMgr.h/.cpp`, `BotAIHazard.cpp` | one `BotHazard::ShapeOf` (i1918b) with dw's reach rules, below |
| `instance_den_of_nalorakk.cpp` | i1918b's file (it contains dv's) |
| `2026_12_18_02` guide SQL, `2026_12_21_03` sentinel hazards SQL, `../i1903dv/boot.check` | this tree's (they hold dx's guide, dw's `from_centre` and the renumbered ids) |
| i1918b's copies of dv's guide SQL (`2026_12_21_02_characters_*`) and Rimeshatter SQL (`2026_12_21_06_world_*`) | removed: this tree carries them as `..._04_...` and `..._07_...` |
| i1918b's `2026_12_21_04_characters_*` (Pulverize) and `2026_12_21_07_world_*` (Nanea's line) | `2026_12_21_05_characters_bot_hazard_spell_area_pulverize.sql`, `2026_12_21_11_world_den_of_nalorakk_enduring_winter_line.sql`; `../i1918b/boot.check` and its README name the new ids |

### dw's reach rules in the shared shape

`BotHazard::ShapeOf` (`BotHazardMgr.cpp`) takes the source's body through `Hazard::SourceReach()` (nothing for a point or a
`from_centre` hazard) and weighs a creature reach by `REACH_SHAPE_WEIGHT` = 1.0 (a whole shape). Its callers:

| caller | use |
|---|---|
| `BotAIHazard.cpp:669` | the hazard escape's shapes (`BotAI::UpdateCombatHazardAvoidance`) |
| `BotAIHazard.cpp:827` | the same function's shapes for a member with a shelter order |
| `BotShelterOrders.cpp:219` / `:221` | the shelter lane's view: the shelters' own effects, and the hazards |

## Hunks of the eight branches in code `slice/i1918a` moved

`git diff 75e66390504..5964a8c3912` over the files i1918a moves code out of. No hunk touches a function named in the table of
`../i1918a/README.md`; one touches state that moved.

| hunk | after the merge |
|---|---|
| `BotDungeonMgrGuideWalk.cpp` `ApplyStagedGuideStart` (du): clears the pull, chain, carry, wipe and recovery state and cancels the recovery and pull-walk orders | unchanged, same function |
| its `run.Gather.RecoveringSinceMs.clear()` | the state is `BotPrepOrders`' `Party.Gather`: new `BotPrepOrders::ForgetRecoveries` (`BotPrepOrdersHold.cpp`), called after the orders are cancelled, with the controller |
| `BotDungeonMgrGuideWalk.cpp` includes | unchanged, plus `BotPrepOrders.h` |
| `BotDungeonMgrMoveGate.cpp` `GateEval` (dt: `BotOfferingOrders::Pick`) and its include | unchanged, same function (i1918a removes only `PrePullOpenerWindow` from the file) |
| `BotDungeonMgr.h` `friend class BotOfferingOrders` | kept beside the two lanes' friends |
| `BotInstanceController.h` `BotCooldownBoard` (du) and `BotRotationMgr.cpp` (dq, du) | auto-merged, not moved code |
| `BotDungeonMgr.cpp`, `BotDungeonMgrHold.cpp`, `BotDungeonMgrPuller.cpp`, `BotAIParty.cpp` | the eight branches change none of them |

## Fixes on the combined tree

**Healing per member of the cooldown plan.** `BotGatherCapacity`'s `PartyHeal` is one party total in health a second: what the
members, the tank included, receive from one another, learned from the peaks under pressure and multiplied by `Scale`.
`OtherSelf` (0 to 0.9) is the share of its lost health a member other than the tank heals back itself; the tank's share is
`TankSelf`. `ProjectFight` lets the capacity answer `loss x (1 - share)`, so one member receives
`PartyHeal x Scale / living members / (1 - OtherSelf)` (`BotCooldownPlan::MemberHealPerSec`, one `[botcooldownplan]` case).
`TankSelf` is not used: `defensive_held` is never asked for the tank, and raid damage windows are weighed per member. The
figure is what healing can answer under pressure, not a measured rate of this pull: at the seed 0.45 it is 1.8 times the
external part, at the 0.9 bound 10 times.

**Two melee rows.** `268_brewmaster.dsl` (Touch of Death 322109) and `71_arms.dsl` (Execute 163201) filter `first(...)` with
`distance <= 0`. A melee spell reaches `max(1.5 + r + 1.33, 5)` yd centre to centre (`r` the enemy's combat reach), that is
`max(1.33, 3.5 - r)` yd edge to edge. No gate answers a spell's reach for an element, and the bound cannot be 1.3: the DSL
reads integers only, and an element's `distance` is whole yards rounded down, so `<= 0` is under 1 yd and `<= 1` would be under
2 yd (out of reach from `r` 1.5 up). The cost: an enemy from 1 yd edge to edge to the reach is not picked by these two rows
(a band of 0.33 yd on a large enemy, up to 2 yd on one of `r` 0.5); the rows that cast at `victim` are unchanged. The target
blocks under `_targeting/` read `distance` from their own source.

## The combined guide (for the landing)

`den-of-nalorakk.guide.diff` is the one patch for the root `dungeon_guides/den-of-nalorakk.guide`: i1903ey's file (dv's and dx's
patches and the `raid_cooldown 1297792` line). It applies to the root file (`git apply --check`). The result is
`guides/den-of-nalorakk.guide` (sha256 0142ba9e992b); `guides/` holds the other two root guides unchanged for the compiler.
`2026_12_18_02` and `2026_12_21_04` are compiled from `guides/` with the slice's world DB; the source paths in the header
comments read `dungeon_guides/`.

## Test files without the precompiled header

On the base, five test files do not compile when compiled without the game target's precompiled header
(`BotQuestGuideParse`, `BotRotationDslFiles`, `BotRotationInterruptRules`, `BotRunTick`, `LfgJoinResultName`). Missing includes
are added to `BotGuideMgr.h`, `BotTravelMgr.h`, `BotQuestMgr.h`, `BotRotationMgrInternal.h` and a forward declaration to
`LFGQueue.h`; every file under `tests/` now passes `clang++ -fsyntax-only` without it. The CMake `tests` target itself is not
built: the slice is configured without `BUILD_TESTING` and the builder has no Catch2 package.

## Healing Tide Totem 108280 (dp makes it heal)

No bot projection or planner counts it by an amount. `BotRotationMgrCooldownOrders.cpp` takes its effect length from the
spell's duration (`EffectMsOf`) and its recovery; `BotEncounterReport.cpp` `HealCooldownLane` only names it. Two learned
figures include heals: the gather capacity's `PartyHeal` learns from the heals of a fight, so it takes the totem in as fights
run; its seed (`HealerSeed`, `bot_heal_model`) was fitted on pulls where the totem healed nothing and so reads low until then.

## Checks on the combined tree

C++ as of 29b146e03c5 (the later commits are evidence).

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903ea --force` | builds, boots, running revision 29b146e03c5 |
| new `DBErrors.log` lines against the bots boot (rev 75e663905045, `DBErrors.log.2026-12-21_20-56-59`) | only the runtime `couldn't load path` with new GUIDs |
| `wow-sql-migration check --stack i1903ea` | ok, 0 pending |
| `tests/run-offline-tests.sh` (objects deleted first) | 719099 assertions in 366 cases pass; `[botdefensive],[botcooldownplan]` 162/22, `[bothazard]` 1058/15, `[botdotaura]` 11/4 |
| `tools/tests/{rotation-dsl-tree,dslcheck-pool,dslcheck-siblings,dslview-kits}.py` with `SRC` the slice tree | pass |
| `compile_dsl.py --verify-migrations` / `--check-spells` | all 54 rows / 13 no-owner findings, the same count as the base |
| `../i1903dt/boot.check` | 6/6 |
| `../i1903dv/boot.check` | 10/10 |
| `../i1903dp/passives.check` | 9/9 |
| `../i1903dx/second-stretch.check` | 19/19 |
| `../i1918b/boot.check` | 5/5 |

The builder container's default user runs the tests with a work directory under `/tmp` (`/build` is not writable for it).
`../i1903dw/offline-escape-tests.sh` includes a Catch2 stand-in that is not in the tree; its `tests/game/BotHazardEscape.cpp`
is part of the run above.

## Third round

### Conflicts and choices

| point | settled |
|---|---|
| `2026_12_18_01` rotation SQL (dr, dy, eb, ed) | one side taken at each merge, regenerated once from the merged `.dsl` files |
| `trinkets.dsl` healer line (dy and eb) | the merge keeps dy's line; the next commits' edit adds eb's `raid_damage_ms` clause. The potion row keeps ed's `not potion_waits_for_lust` |
| `BotRotationMgr.h` (du's `DefensiveHeldForWindow` and eb's `RaidDamageMs`) | both |
| `slice/i1903ed` merge base | this tree holds du's commits under other hashes, so a plain merge conflicts in du's code. The merge applies ed's own commits over `665f8d4d8ae` (`git merge-tree --merge-base`); only the rotation SQL then differs |
| world migrations `2026_12_21_06`/`_07` of dr and `_06` of eb | `_12` Outlaw energy, `_13` Anger Management, `_14` Soulcoiler Ritual Vessel; `../i1903dr/boot.check` and `../i1903eb/mitigation.check` name them |
| Wildshape Mastery heal 441688 | it is a rolling periodic aura (`SPELL_ATTR10_ROLLING_PERIODIC`), so the core carries the running heal. The script's remainder is removed; dividing by `ticks + 1` would count the remainder twice |
| Unseen Slash 1271863 | rolling: the core carries the attack power share, but not the Unseen Attack multiplier's change to it (`ChangeAmount` leaves the estimate the carry reads). The script keeps that part only |

### Edits

- Healer trinket: in a running keystone against the key's boss 2.5 to 8 s before a raid damage window, or two members other
  than the tank projected to lose 35% within 5 s, or the stand (the last two changed by the fourth round, below).
- `264_restoration.dsl`: `include _kits/dispel_assigned.dsl 383013`.
- `71_arms.dsl`: the two stance rows of `../i1903eb/README.md`. Inside a raid damage window no row switches to Battle Stance
  (the second row and the step 2 row are excluded by `raid_cooldown_window` and `not has_aura(386208)`); with Die by the Sword up
  the stance is left as it is. All rows are gated by `knows`, so a Warrior without 386208 or 386164 is unaffected. After a window
  the Warrior stays in Defensive Stance until a stacked pack outside a window (also out of combat).
- `BotGatherCapacity.cpp`: `LustReady` also requires `!BotLustOrders::Holds`. No read is circular within a tick: `Holds` reads the
  schedule's stored answer and `BotLustOrders::Update` reads the capacity lane's stored decision, fit and forecast. Across ticks
  they feed each other: a held haste projects a smaller gather, and the schedule takes the next part to be as small as the last
  (`Taken`), which favours holding. The answer is that of the last stand, up to the next fight's first tick. `LustReady` reads
  `Player` and controller state and has no offline test; `tests/game/BotLustSchedule.cpp` covers the schedule.

### Refresh totals

Per tick `t`, one refresh after the first tick with a second hit of the same size. "Total" is ticks already dealt plus the
refreshed aura's ticks; it must be `D1 + D2`. None of these periods is hasted.

| spell | ticks `T` | script passes | core adds | total |
|---|---|---|---|---|
| Tear 391356 (not rolling), `D` 400 | 4 | `(400 + 300) / 5 = 140` | nothing | `100 + 5 x 140 = 800` |
| Purified Spirit 450820 (not rolling), `D` 400 | 4 | `(400 + 300) / 5 = 140` | nothing | `100 + 5 x 140 = 800` |
| Wildshape Mastery heal 441688 (rolling), `D` 400 | 4 | `400 / 4 = 100` | `(300 - 100) / 5 = 40` | `100 + 5 x 140 = 800` (before 1100) |
| Burning Blades 1245654 (rolling), `D` 300 | 3 | `300 / 3 = 100` | `(200 - 100) / 4 = 25` | `100 + 4 x 125 = 600` (before 800) |
| Unseen Slash 1271863 (rolling), attack power tick 100, both Unseen Attacks x2, `D` 600 | 3 | `(100 x 3 + 100 x 2) / 4 = 125`, plus the core's own 100 | `(200 - 100) / 4 = 25` | `200 + 4 x 250 = 1200` (before 1500) |

Frantic Frenzy 1244079 carries no damage: each strike runs the duration again from the kept tick, which the core does
(`../i1903ec/README.md`, 5.81 ticks against the reference's 5.82 after one refresh). Its script is removed; `..._08_...` deletes
the row and no longer inserts it.

### Lines of the branches that are not in this tree

Added source lines (without `docs/` and the generated rotation SQL) missing from the combined tree:

| branch | added | missing |
|---|---|---|
| dr | 291 | none |
| dy | 261 | 1: the healer and damage dealer trinket row, replaced by the row that holds both clauses |
| ec | 432 | none |
| eb | 349 | 1: the same row |
| ed (over du) | 931 | none |

`../i1903dy/README.md` names a Spell Reflection row for `71_arms.dsl` (only ahead of a party-wide hit). It is not applied: dr's row
(on cooldown with a target) stands.

### Checks

C++ and SQL at fbe7a080f8f.

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903ea --force` | builds, boots, running revision fbe7a080f8f |
| `tests/run-offline-tests.sh /tmp/i1903ea-t` (no earlier objects) | 719214 assertions in 387 cases pass |
| `tools/tests/{rotation-dsl-tree,dslcheck-pool,dslcheck-siblings,dslview-kits}.py`, `dslcheck.py --check-engine` | pass |
| `compile_dsl.py --verify-migrations` / `--check-spells` | all 54 rows / 13 no-owner findings, as before |
| `../i1903dr/boot.check`, `../i1903eb/mitigation.check` | 10/10, 8/8 |
| `dt`, `dv`, `dp`, `dx`, `i1918b` boot checks | 6/6, 10/10, 9/9, 19/19, 5/5 |
| `DBErrors.log` against the previous round's last boot | only `couldn't load path` with new GUIDs |
| failed `Validate()` lines | 53, no new one |
| `wow-sql-migration check --stack i1903ea` | ok, 0 pending |

## Fourth round

### Conflicts and choices

| point | settled |
|---|---|
| `BotDungeonMgr.h`, `BotDungeonMgrData.cpp` (i1918c) | this tree's `PullChainOf` stays, the gate accessors go |
| `BotDungeonMgrMoveGate.cpp` (i1918c) | the file is i1918c's (no `GateEval`, `GatePending`, `GateAct`). This tree's one difference from `slice/i1918a` in those three, the healing-cost spawn choice of `GateEval`, is ported: `BotGateOrders::ChooseSpawn` calls `BotOfferingOrders::Pick` and its `pick` row carries `costs`. `GatePending` and `GateAct` were the same as `slice/i1918a` |
| `BotInstanceController.h` comment on `Update` (i1918c) | names both the gates' and the shelter orders |
| `BotOrderBoard.h` `OrderKind` (i1918c) | `Prep`, `Gate`, `Shelter` |
| i1903dx's second-stretch migration (i1903ee brings it as `2026_12_21_06`) | left out: the same file is this tree's `..._10_...` |
| `../i1903dx/second-stretch.check` (i1903ee) | i1903ee's two `DamageModifier` values, this tree's `..._10_...` id |
| i1903ee's hit-size migration `2026_12_21_07` | `2026_12_21_15_world_den_of_nalorakk_hit_sizes.sql`; `../i1903ee/hit-sizes.check` names it |
| i1903ee's guide patch | the same bytes as `den-of-nalorakk.guide.diff` here: the union is unchanged, `git apply --check` passes on a copy of the root file and gives `guides/den-of-nalorakk.guide`. A recompile of both guide migrations from `guides/` differs only in the source paths of the header comments, so neither file changes. The patch is now tracked (`*.diff` is gitignored) |
| `2026_12_18_01` rotation SQL (i1903ef) | regenerated from the merged `.dsl` files |
| `BotDispelPlanner.cpp` (i1903ef) | auto-merged; i1903eb's group cure and i1903ef's order and healer rule both stand. The healer rule asks `SpellFor`, which skips group cures, and a healer given a group order in the same plan is busy |
| `264_restoration.dsl` (i1903ef) | auto-merged; both dispel includes stand ahead of the Ancestral Vigor rows |

No two reviewed changes were found to contradict each other in behaviour.

### Edit: the healer's trinket in an encounter boss's pull

New gate `encounter_in_progress` (`InstanceScript::IsEncounterInProgress`). In a running keystone, while it is true, the
healer's trinket line spends the trinket only in the `raid_damage_ms` window: the projected-loss clause and the guide
stand's clause are both off. The Spirit of Hunger's pull is not an encounter, so both still apply there. The gate reads the
instance and has no offline test; the rotation file test parses the line.

`boss_event_cast` SQL regenerated: one script line number (Nalorakk).

### Added source lines of the three branches that are not in this tree

Without `docs/` and generated rotation SQL; renamed migrations compared under their new ids.

| branch | added | missing |
|---|---|---|
| i1918c | 1066 | 30: the 26 lines of `ChooseSpawn`'s own spawn choice and pick row (replaced by the `BotOfferingOrders::Pick` port) and its braces, the `Update` comment line and the `OrderKind` line (both joined with this tree's) |
| i1903ee | 317 | none (its one edit of the Sentinel guide migration is in this tree's `2026_12_21_04`) |
| i1903ef | 270 | none |

### Checks

C++ and SQL at 453753013bf.

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903ea --force` | builds, boots, running revision equals the tip |
| `tests/run-offline-tests.sh` (new object directory) | 719305 assertions in 398 cases pass |
| `tools/tests/{rotation-dsl-tree,dslcheck-pool,dslcheck-siblings,dslview-kits,bot-event-log-schema}.py`, `dslcheck.py --check-engine` | pass |
| `tools/tests/bot-state-teardown.py` | 14 findings, the count `../i1918c/README.md` gives for its base |
| `compile_dsl.py --verify-migrations` / `--check-spells` | all 54 rows / 13 no-owner findings, as before |
| `../i1903dr/boot.check`, `../i1903eb/mitigation.check`, `../i1903ee/hit-sizes.check` | 10/10, 8/8, 4/4 |
| `dt`, `dv`, `dp`, `dx`, `i1918b` boot checks | 6/6, 10/10, 9/9, 19/19, 5/5 |
| `bots navlinks reload` | gate of boss 241812 (map 2825, world state 921911 >= 1, 6 spawn entries) and of 257361 (map 3004, 31579 >= 100, 1) |
| `DBErrors.log` against the previous round's last boot (5cf25ff236eb) | only `couldn't load path` with new GUIDs |
| failed `Validate()` lines | 53, the same lines |
| `wow-sql-migration check --stack i1903ea` | ok, 0 pending |

## Fifth round

No two reviewed changes were found to contradict each other in behaviour.

### Conflicts and choices

| point | settled |
|---|---|
| `71_arms.dsl` Spell Reflection 23920 (i1903eh) | eh's row (`projected_loss_pct(3000) >= 25`, no `victim`) replaces the on-cooldown row; this tree's two stance rows stay; `../i1903dr/boot.check` reads the new row |
| `71_arms.dsl` Execute on a pack enemy and Mortal Strike (i1903ej) | Mortal Strike stands above the two Executes that cost Rage (ej); the pack-enemy Execute keeps this tree's `distance <= 0` (ej's branch still has `<= 3`) |
| `Spell::CheckCast` (ej over eh's copy of the same core commit) | once, with ej's `TRIGGERED_DONT_REPORT_CAST_ERROR` |
| `RunDslRotation` `casting_disabled` (both) | eh's (a cast with `castFlags == TRIGGERED_NONE`); ej's dropped |
| rotation SQL | regenerated once from the merged `.dsl` files |
| i1903ei's base | ei is merged over its own merge of ds and eb (`git merge-tree --merge-base 5904c1c03b4`), so only its commits apply. Its `Unit.cpp` and `spell_monk.cpp` changes merge clean |
| Soulcoiler Ritual Vessel migration | renamed here (`_14`) and on ei (`_07`): `_14` kept, once |
| `Unit::GetArmorConstantOf(attacker, attackerLevel)` | the same function and the same level argument at its three callers on this tree and on ei |
| `../i1903ej/boot.check` | names this tree's `_13` Anger Management id |

### Edits

**Sentinel of Winter's level** (`2026_12_21_16_world_den_of_nalorakk_sentinel_level.sql`). The Hoardmonger's and Nalorakk's rows carry
`LevelScalingDeltaMin/Max` 2 on difficulties 0, 8 and 23, with `ContentTuningID` 0 on 8 and 23 (the map's: 1279 and 3025).
244100 has delta 0 on all three; its 8 and 23 rows now carry 2. It is level 92 to a level 90 player, so creature attacks never
miss on it (i1903ei's rule), and the party's attacks meet a creature two levels up, as at the other two bosses. Health and damage
need no correction (computed from the client data and the world DB, not read from a pull):

| at +24, Mythic Keystone | level 90 | level 92 |
|---|---|---|
| base health (141,482 x content tuning 1279's 4.585 x HealthModifier 31.5) | 20.43M | 20.43M |
| health with +24's 6.98 and Tyrannical's 1.25 | 178M | 178M |
| swing before mitigation (6,855.7 dps x 1.9393 x 1.621 x 1.25 x 2 s x 5.6 x 6.98 x 1.15) | 2,422k | 2,422k |

The `ExpectedStat` rows of levels 90 and 92 are equal in every column, class 4's `ExpectedStatMod` is 1.0, and
`creature_classlevelstats` gives class 4 no attack power and no mana at either level.

**The damage potion before the key.** The reference Brewmaster, Restoration and Arms drink Liquid Luster 2.0 to 2.7 s before the
timer starts (buff ends at 27.3 to 28.0 s) and a potion again at 33.3 s (Light's Potential), 34.3 s and 55.1 s
(`wcl-ref events 12825 --ref 'Rq8vjW6TXLaMwYPA#1' --ability 1236616,1295132,1236994`). The potions share spell category 4 with
a 300 s cooldown, so on retail the timer's start ends it.

- `ChallengeModeRun::BeginTimer` ends every player's category 4 cooldown. This is a core change for all keystone players.
- `_shared/prekey_potion.dsl` (included by 268, 264 and 71 only): `use_item damage_potion` while `keystone_start_ms` is in
  1..2500. During the countdown the keystone lane reads only the rotation's `damage_potion` rules
  (`BotRotationMgr::UsePreStartPotion`).
- `../i1903ei/den-key24.stage`: one more potion for those three.
- The Brewmaster drinks what it carries, Light's Potential (Agility), not the reference's Liquid Luster: `use_item` takes the
  strongest item of the category, so carrying both would not choose.
- No offline test: the window is the rule's own numbers. No keystone was started, so the drink is **not exercised**.

### Added source lines of the three branches that are not in this tree

Each branch's own commits, without `docs/` and generated rotation SQL.

| branch | added | missing |
|---|---|---|
| i1903eh | 395 | 4: two comment lines of the Spell Reflection rule (rewrapped into this tree's stance comment); `CheckCast`'s comment line and test (ej's) |
| i1903ej | 73 | 2: the comment and the `if` of its own `casting_disabled` check (eh's stands) |
| i1903ei | 329 | none |

### Checks

C++ and SQL at 53989acade5.

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903ea --force` | builds, boots, running revision equals the tip |
| `tests/run-offline-tests.sh` (new object directory) | 719345 assertions in 407 cases pass; `[botkick],[Stagger],[CreatureMissChance]` 139/26 |
| `tools/tests/{rotation-dsl-tree,dslcheck-pool,dslcheck-siblings,dslview-kits,bot-event-log-schema}.py`, `dslcheck.py --check-engine` | pass |
| `tools/tests/bot-state-teardown.py` | 14 findings, as before |
| `compile_dsl.py --verify-migrations` / `--check-spells` | all 54 rows / 13 no-owner findings, as before |
| `../i1903ej/boot.check`, `../i1903dr/boot.check` | 7/7, 10/10 |
| `eb`, `ee`, `dp`, `dt`, `dv`, `dx`, `i1918b` checks | 8/8, 4/4, 9/9, 6/6, 10/10, 19/19, 5/5 |
| `bots navlinks reload` | gate of boss 241812 (map 2825, world state 921911 >= 1, 6 spawn entries) and of 257361 (map 3004, 31579 >= 100, 1) |
| `DBErrors.log` against the previous round's boot (7c077dcad29) | only `couldn't load path` with new GUIDs |
| failed `Validate()` lines | 53, no new one |
| `wow-sql-migration check --stack i1903ea` | ok |
| `../i1903ei/den-key24.stage` (with the added potions) | 61 lines, 61 ok, 0 failed; bots removed afterwards |

Sheets read with `bots stats` after the load, crit / haste / mastery / versatility, before any consumable (the bots stand outside
the instance), then with each one's flask and weapon oil added, against i1903ei's reference sheets:

| bot | read | with flask and oil | reference |
|---|---|---|---|
| Brewmaster | 1160 / 215 / 820 / 956 | 1160 / 215 / 820 / 1121 | 1154 / 215 / 818 / 1123 |
| Restoration | 1166 / 617 / 633 / 618 | 1166 / 617 / 633 / 783 | 1154 / 621 / 634 / 785 |
| Feral | 782 / 901 / 1306 / 164 | 798 / 917 / 1481 / 164 | 788 / 917 / 1481 / 164 |
| Arms | 1097 / 975 / 845 / 123 | 1113 / 1166 / 845 / 123 | 1115 / 1167 / 830 / 119 |
| Outlaw | 1003 / 945 / 496 / 589 | 1035 / 977 / 496 / 754 | 1041 / 958 / 514 / 747 |

The added figures (flask 165 Thalassian, 175 Magisters and Blood Knights; oil 16 crit and haste per weapon) are arithmetic, not a
read of a buffed bot.

## Sixth round

No two reviewed changes were found to contradict each other in behaviour.

### Conflicts and choices

| point | settled |
|---|---|
| merge bases of el, ek, en | each holds merges this tree already has: only its own commits are applied (`git merge-tree --merge-base` b87d0c560c3, 2e270d7c564, a306cf4fe89) |
| `AuraEffect::CalculateAmount` (ek) | this tree's `GetRemainingTicksWithShare` stays; ek's whole-duration fraction is not taken |
| `Spell::CheckCast` (ek) | this tree's `IsCastingDisabledFor` and triggered-flag test stay; ek's `!IsTriggered()` is not taken |
| Unseen Slash 1271863 (ek and this tree) | ek's version: the multiplier's change to the attack power share is the cast's base points, so the core's estimate holds it and the rolling carry takes it over; `spell_dru_unseen_slash_bleed` and its `spell_script_names` row are removed (it replaces the third round's script part) |
| `spell_monk_stagger::Absorb` (el) | `StaggerRules` stays; the Breath of Fire block is removed. The core applies aura type 269 in `SpellDamageBonusTaken` and `MeleeDamageBonusTaken`, ahead of the absorb. No bot code reads the old aura type name or the Breath of Fire aura, so the 5% counts once |
| `103_feral.dsl` (el's Fluid Form Rake and ek's Prowl rows) | auto-merged, unchanged: el's row needs `not own_aura_up(768)`, and Prowl's stealth exists only in Cat Form, so it cannot break it |
| `bot_boss_event_cast` SQL (eo) | regenerated from the merged scripts (one line number of Nalorakk) |
| i1918b's shelter lane (eo) | the merged diff of every source file of eo equals eo's own diff, so nothing else of the lane changed |
| rotation SQL (el, ek, en) | this tree's side at each merge, regenerated once at the end |
| world migrations | el `_14` -> `2026_12_21_17`, ek `_14` -> `2026_12_21_18`, em `_12` -> `2026_12_21_19`; `../i1903el/boot.check` names `_17`. No other migration writes creature 245567's SmartAI row id 0 |
| `2026_12_19_14` (ek removes the Unseen Slash row from it) | re-applied at boot; no later migration writes a row of its script names, so the re-run undoes nothing |

### Edits

**The potion before the key** (supersedes the fifth round's "the Brewmaster drinks Light's Potential").
`use_item <category> [spell]` names an item by its on-use spell. `_shared/prekey_potion.dsl` names Liquid Luster 1295132; the
rotation's unnamed `damage_potion` rules take that one last (`BotConsumables::Choice`), so a bot that carries a second kind
drinks it in the fight, and a bot with one kind drinks that. No damage potion is used while another damage potion's buff is up:
the timer's start ends the cooldown, and the second potion would otherwise land on the first one's buff (the reference's second
is at 33.3 s). `../i1903ei/den-key24.stage` gives the Brewmaster one Liquid Luster 271886 beside its Light's Potential. Taking
"another potion than the fight's" instead would not do: both are item level 278, so the fight's strongest is the higher item
entry, Liquid Luster. Not exercised: no keystone was started, and `Use` has no offline test.

**Flame Shock and Lava Burst** (`264_restoration.dsl`, steps 9 and 10): held by three members at 90 percent or less, or one
at 80, in place of any member at 90 or less. Chain Lightning and Lightning Bolt keep the earlier test. The rows stand where
they stood, behind every heal and dispel row.

One comment of `_shared/trinkets.dsl` follows the potion change.

### Added source lines of the five branches that are not in this tree

Each branch's own commits, without `docs/` and generated rotation SQL; renamed migrations compared under their new ids.

| branch | added | missing |
|---|---|---|
| el | 300 | none |
| ek | 67 | 8: the five lines of its `CalculateAmount` carry and the three of its `CheckCast` test (above) |
| en | 263 | none |
| em | 528 | none |
| eo | 318 | 1: a boss event cast row whose line number the regeneration moved |

### Checks

C++ and SQL at af99c43ba28 (the later commits are evidence).

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903ea --force` | builds, boots, running revision equals the tip |
| `tests/run-offline-tests.sh /tmp/i1903ea-off` (directory removed first) | 719540 assertions in 423 cases pass |
| `tools/tests/{rotation-dsl-tree,dslcheck-pool,dslcheck-siblings,dslview-kits,bot-event-log-schema}.py`, `dslcheck.py --check-engine` | pass |
| `tools/tests/bot-state-teardown.py --ref slice/i1903ea` | 19 findings, the same as `--ref 9ac5fad7b0e` |
| `compile_dsl.py --verify-migrations` / `--check-spells` | all 54 rows / 13 no-owner findings, as before |
| `sixth-round.check` | 9/9 |
| `../i1903el/boot.check` | 12/12 |
| `dr`, `eb`, `ee`, `ej`, `dp`, `dt`, `dv`, `dx`, `i1918b` checks | 10/10, 8/8, 4/4, 7/7, 9/9, 6/6, 10/10, 19/19, 5/5 |
| `bots navlinks reload` | gate of boss 241812 (map 2825, world state 921911 >= 1, 6 spawn entries) and of 257361 (map 3004, 31579 >= 100, 1) |
| `DBErrors.log` against the previous round's boot (9ac5fad7b0e) | only `couldn't load path` with new GUIDs; 441346's missing `spell_proc` line is gone, and one proc count fell from 47 to 46 |
| failed `Validate()` lines | 53, the same lines |
| `wow-sql-migration check --stack i1903ea` | ok, 0 pending |
| `../i1903ei/den-key24.stage` | 62 lines, 62 ok, 0 failed; bots deleted afterwards |

## Seventh round

No two reviewed changes were found to contradict each other in behaviour.

### Conflicts and choices

| point | settled |
|---|---|
| i1903ep, i1903eq, i1903et | no textual conflict. The one record of members away (`Gates.Away`, `BotPrepOrders::TrackAway`) comes with ep; the comments above `UpdateLeftover` and `SupplyConsumables` stand above their functions |
| `BotBoonOrders.cpp` (i1918d), three hunks | this tree's tests (the boon fetch, `FightsBesidesLeftover`), with `BotCrossOrders::IsCrossing`; i1918d's side of the hunks predates the fetch |
| `BotBoonOrders.cpp`, `BotGateOrders.cpp` calls that merged without a conflict | `sBotDungeonMgr->IsCrossing` to `BotCrossOrders::IsCrossing` |
| `BotAIParty.cpp` includes (i1918d) | both |
| rotation SQL (i1918d) | regenerated once from the merged `.dsl` files |
| `bot_boss_event_cast` SQL | the compiler gives the merged file as it is: no commit |
| migration ids | ep brings `2026_12_21_06_characters_bot_dungeon_gate_stage.sql`, free here; no other branch adds SQL |

### Edits

- `Bot.Dungeon.WalkOnLeftoverSeconds = 4` with its comment block is in the slice's `bots.conf`.
- `bot-state-teardown.py`: 19 findings before, 0 after. 14 are also in bots 75e66390504 (`_coverReachLogMs`, `_walkIn`, the
  carry lane's `Waiting`, the recovery's `Call`/`Released`/`Holds`/`DeathAt`, the gather capacity's `Share`/`LastHealth`/`Members`/
  `Creatures`/`Seen`/`Parties`, `KeystonePulls`); 5 came with merged branches (`Spikes`, the lust schedule's `Fighting` and
  `Schedules`, the shelter lane's `Members` and `Parties`). Tags alone where the state is already dropped. Two owners did not
  drop theirs and now do: `BotDungeonMgr::StopBot` erases the walk-in record (`_walkIn`, also counted by `CountBotState`), and
  `BotInstanceController::EndRun` erases a party's Bloodlust schedule and keystone trash pull (`Lust.Schedules`,
  `Lust.KeystonePulls`). Per-member entries inside a run's state (recovery, gather capacity) are dropped when the run ends, not
  when one member leaves. `_coverReachLogMs` is a `uint32`, so it carries no tag.
- One comment names `BotCrossRules::LONG_APPROACH_MS` where it named a removed constant.

### Added source lines of the four branches that are not in this tree

Each branch's diff from what this tree already held, without `docs/` and generated rotation SQL.

| branch | added | missing |
|---|---|---|
| i1903ep | 2856 | 16: the Flame Shock and Lava Burst rows (this tree's sixth-round rule stands); 11 lines of `BotGateOrders.cpp` and `BotBoonOrders.cpp` that ask the crossing and 1 comment naming `_navMutex` (renamed by i1918d); the `Update` comment line and the `OrderKind` line (joined with `Cross`) |
| i1903eq | 288 | none |
| i1903et | 285 | none |
| i1918d | 2564 | 3: the crossing tests of `BotBoonOrders.cpp`, joined with this tree's boon fetch and leftover tests |

### Checks

C++ and SQL at 8190ce22c77 (the later commits are evidence).

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903ea --force` | builds, boots, running revision equals the tip |
| `tests/run-offline-tests.sh /tmp/i1903ea-t5` (no earlier test objects) | 719744 assertions in 452 cases pass |
| `tools/tests/{rotation-dsl-tree,dslcheck-pool,dslcheck-siblings,dslview-kits}.py`, `dslcheck.py --check-engine` | pass |
| `tools/tests/bot-state-teardown.py --ref slice/i1903ea` / `bot-event-log-schema.py --ref slice/i1903ea` | 0 findings / schema unchanged (v8) |
| `compile_dsl.py --verify-migrations` / `--check-spells` | all 54 rows / 13 no-owner findings, as before |
| `sixth-round.check`, `../i1903el/boot.check` | 9/9, 12/12 |
| `dr`, `eb`, `ee`, `ej`, `dp`, `dt`, `dv`, `dx`, `i1918b` checks | 10/10, 8/8, 4/4, 7/7, 9/9, 6/6, 10/10, 19/19, 5/5 |
| ep, eq, et, i1918d | no boot check file |
| `bots navlinks reload` | 116 links on 6 maps (7, 3, 2, 1, 2, 101) and the 2 gates (241812, 257361) |
| `DBErrors.log` against the previous round's boot | only `couldn't load path` with other GUIDs |
| failed `Validate()` lines | 53, the same lines |
| `wow-sql-migration check --stack i1903ea` | ok, 0 pending |
| `../i1903ei/den-key24.stage` | 62 lines, 62 ok, 0 failed; bots deleted afterwards |

## Eighth round

No two reviewed changes were found to contradict each other in behaviour. One unit mismatch between i1903ew and i1903ey is
settled by an edit (below).

### Conflicts and choices

| point | settled |
|---|---|
| i1903er | no textual conflict (`git merge-tree --merge-base e7367d8f212`, its merge of i1903ej). `AuraEffect::CalculateAmount` keeps `GetRemainingTicksWithShare` and the refresh rules; er's `CalcHastedDuration` gives the new length |
| `2026_12_18_01` rotation SQL (ew, ey) | regenerated once from the merged `.dsl` files |
| `2026_11_14_02` boss event cast SQL (ey) | regenerated from the merged scripts (line numbers) |
| `tests/game/BotCooldownSequence.cpp` (ew, ey) | both test cases |
| `103_feral.dsl` (ew, ey, ek, el) | auto-merged: the potion rule waits for the planned Bloodlust, the Bear Form row stands ahead of step 1, Prowl and Rake keep their places. el's Fluid Form Rake can cast from Bear Form, on the same global cooldown as the Cat Form row |
| `BotAIHazard.cpp` (ey, i1918b) | auto-merged: ey's change is the escape budget of an announced impact; the shelter and hazard rules are unchanged |
| migration ids | none of the three branches adds a migration |

### Edit: the window weight's unit

`ProjectWindows` compares a window's weight with the members' health (ew's `Fresh`). A learned hit is what `Unit::DealDamage`
records, damage and absorbed: after the member's reductions, before absorbs. ey's weight from spell data (`SpellDataDamage`,
`CollectTimelineWindows`) was `EstimateHitDamage`, which applies armor only: magic damage before versatility and damage-taken
auras. Both now apply `Unit::SpellDamageBonusTaken` of the member the weight is read for (`anchor`). For a declared cast the
smaller of its `DamageShare` and that factor is used, since a member behind the barrier already carries 1261781 and the product
would count it twice. The healer's projection is unchanged. No offline test (it reads `Player`); no first pull was staged.

### Haste counted once

Of the scripts bound (`spell_script_names`) to the 374 spells with the attribute (`../i1903er/spells.txt`), three write a
duration or a period: `spell_warr_bladestorm_imminent_demise` (the unhasted period by its strike count, which the core then
hastes), `spell_dh_demonic_havoc` (extends Metamorphosis) and `spell_hun_boomstick_tier_set` (extends another buff by a fixed
time). None multiplies by haste. Killing Spree's script sets the length from the already hasted period.

### Added source lines of the three branches that are not in this tree

Each branch's own changes, without `docs/` and generated rotation SQL.

| branch | added | missing |
|---|---|---|
| i1903er | 106 | none |
| i1903ew | 32 | none |
| i1903ey | 266 | 5: one boss event cast row whose line number the regeneration moved; four lines of the window weight (the edit above) |

### Checks

C++ as of eeae5f0b8cc, SQL as of 5acfd7e1f0d (the later commits are evidence).

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903ea --force` | builds, boots, running revision equals the tip |
| `tests/run-offline-tests.sh /tmp/i1903ea-t10` (builder's default user, new directory) | 737930 assertions in 459 cases pass |
| `tools/tests/{rotation-dsl-tree,dslcheck-pool,dslcheck-siblings,dslview-kits}.py`, `dslcheck.py --check-engine` | pass |
| `tools/tests/bot-state-teardown.py --ref slice/i1903ea` / `bot-event-log-schema.py --ref slice/i1903ea` | 0 failing / 0 failing |
| `compile_dsl.py --verify-migrations` / `--check-spells` | all 54 rows / 13 no-owner findings, as before |
| `er`, `ey`, `dp`, `dr`, `dt`, `dv`, `dx`, `eb`, `ee`, `ej`, `el`, `i1918b` checks, `sixth-round.check` | 5/5, 4/4, 9/9, 10/10, 6/6, 10/10, 19/19, 8/8, 4/4, 7/7, 12/12, 5/5, 9/9 |
| `bots navlinks reload` | 116 links on 6 maps and the 2 gates |
| `DBErrors.log` against the previous round's boot | no new line form |
| failed `Validate()` lines | 53 |
| `wow-sql-migration check --stack i1903ea` | ok, 0 pending |
| `../i1903ei/den-key24.stage` | 62 lines, 62 ok, 0 failed; bots deleted afterwards |

## Files a later branch meets

| branch | files already changed here |
|---|---|
| i1903er and later | `SpellAuras.cpp` (`CalcHastedDuration`), `BotRotationMgrCooldownOrders.cpp`, `BotRotationMgrHealProject.cpp`, `ScriptedCreature.h`, `103_feral.dsl` |
| any branch on the base | `BotDungeonMgr*.cpp` (party holds and first gather are in `BotPrepOrders*`, shelter in `BotShelterOrders`, gates in `BotGateOrders`, nav-link crossing in `BotCrossOrders`; `../i1918d/README.md` has the renames), `BotOrderBoard.h/.cpp`, `BotOrderEmit.cpp`, `BotInstanceController*`, `BotHazardMgr.h/.cpp`, `BotAIHazard.cpp` (shapes come from `ShapeOf`), `SpellAuraEffects.cpp` (partial ticks, refresh), world ids up to `2026_12_21_22`, characters ids up to `2026_12_21_12` |

## Plan for the staged check (not run)

One plan, at key level **+20**. Stages: `den-key20.stage` of this directory, nine parties (the parties, gear and consumables of `den-key24.stage`, keystone 586 at 20;
it replaces every `den-key24.stage` and `../i1903ei` stage an earlier round names); then, for the two later bosses, the same followed by
`../i1903du/atboss-sentinel.stage` and `atboss-nalorakk.stage`. `DB` is the run's telemetry database, `RUN` its run id. ds's
readers take the cut that `../i1903ds/ext.py SRC OUT` writes. Also run `python3 ../i1903dp/fight-check.py DB` (exit 0; every
line fails on the i1903dj telemetry).

The expected values are the branches' own estimates, replays or projections, each made without the other branches. dp changes
healing amounts and Healing Tide, so dq's healing rows are no longer its change alone; dx changes the creatures of the second
stretch.

### Key level +20: what to read first

`../i1903fq/levels.py`, 400 parties a level on the learned values of our +24 parties, limit 1921 s, a death 35 s: at +20 nine draws of ten are in time with up to two
deaths (100 / 98 / 94 / 89% with 0 / 1 / 2 / 3); at +24 the median is 2370 s, 449 s over. The simulation is of i1903fq's tree: it holds neither fm, i1918e, fj, fo nor fn.

| level | median (10-90%), s | in time with 0 / 1 / 2 / 3 deaths |
|---|---|---|
| +15 | 1309 (1240-1383) | 100 / 100 / 100 / 100% |
| +16 | 1371 (1299-1447) | 100 / 100 / 100 / 100% |
| +17 | 1438 (1364-1517) | 100 / 100 / 100 / 100% |
| +18 | 1512 (1437-1605) | 100 / 100 / 100 / 100% |
| +19 | 1599 (1516-1727) | 100 / 100 / 100 / 98% |
| **+20** | **1689 (1582-1819)** | **100 / 98 / 94 / 89%** |
| +21 | 1817 (1703-1947) | 87 / 75 / 64 / 50% |
| +22 | 1949 (1831-2108) | 41 / 26 / 16 / 6% |
| +23 | 2113 (1973-2338) | 2 / 0 / 0 / 0% |
| +24 | 2370 (2183-2603) | 0 / 0 / 0 / 0% |
| +25 | 2645 (2421-2955) | 0 / 0 / 0 / 0% |

The three first checks:

| number | expected at +20 | command |
|---|---|---|
| The Hoardmonger dead / key done | 626 s / 1689 s (1582-1819) | `tools/observe/observe SLICE logs --grep 'Mythic\+'` |
| overlap after The Hoardmonger | `leftover` rows `overlap` with `route_pull` 17 or more; none = the carry list still blocks | `observe SLICE logs --log Bots.log --since-boot --grep 'pull.leftover'` or the archive's `Group.pull.leftover` |
| Nanea | a `walk_on` row with `within_s` 8.7 before route pull 28 | same |

Then the rest of fq's and fn's rows (`DB` the run's telemetry database):

| from | number | command or source | before | expected |
|---|---|---|---|---|
| fq | walks | `Combat.encounter.move_ability` rows with `why` travel, result ok | none | 5 or more a key by the tank and the Druid |
| fq | a pack woken by a dash | `pull.add` rows within 5 s of a travel dash | | 0 |
| fq | table loaded | `observe SLICE logs --grep 'bot walk abilities'` | | `Loaded 22 bot walk abilities (0 refused)` |
| fn | finished Earth Bolts, 1 / 2 / 3 Tenders alive | `../i1903fn/casts.py` (add the archive to `SETS`), then `table.py` | 10% / 13% / 54% | lower with 1 and 2 |
| fn | finished Healing Breezes | same | 18% | lower |
| fn | "ordered, not carried out in time" of the finished | `../i1903fn/causes.py` | 56% | clearly lower; if not, the hand-over does not work in the server |
| fn | seconds into the cast at the kick, median; casts with two members' kicks | `causes.py`, `unfired.py` | 0.13; 0 | about 1.2; 0 |
| fn | `stop_order`, `interrupts_short`, `kicks_freed` | the queries of `../i1903fn/README.md` | none | present |

### Numbers below that depend on the level

A level above +10 is 10% of enemy health and damage, so a +24 damage or health figure is 0.683 of itself at +20 (Tyrannical and Fortified apply at both). The +20 values:

| row | +24, as written below | at +20 |
|---|---|---|
| dx: Grizzled Warbringer rider 1311572, unmitigated | about 0.91M | about 0.62M |
| dx: Ruthless Totemcaller's two swings | about 1.04M / 0.52M | about 0.71M / 0.36M |
| du: hit after mitigation at the second bellow, Outlaw / Feral | about 500k / 370k | about 340k / 250k |
| eb: hit after mitigation / health lost; lost, the three other rows | 915k / 515k; 310-350k, 270k, 250k | 625k / 350k; 210-240k, 185k, 170k |
| i1903ee: Fractured Shivercore maximum health | 5.66M | about 3.87M |
| fk: tank's landed damage at The Hoardmonger | near 0.8M a second, not above 1.0M | near 0.55M, not above 0.68M |
| fl: learned spike of 250478, 241911, 245146 | 0.8M, 0.5M, 1.0M | 0.55M, 0.34M, 0.68M |
| fn: what one finished Earth Bolt costs | 549k | about 375k |
| the key's time (fl's 2508 s) | | 1689 s, the table above |

`--level 24` in the commands of `../i1903fl` (`after_clock.py`) and `../i1903eo` (`ours_rest.py`) is `--level 20` for this run.

**These stay +24 numbers**, with no conversion here: every time in seconds (dt's, eg's, ex's, ff's and the merged route pull and Hoardmonger times, fl's valley and Winter
seconds, eo's), the death counts and death rates (dy, du, es, fd, i1918e), the reference kill times and damage-taken bands (dv, fh; `telemetry ... --ref` compares with
a +24 kill), the healing demand (dq's k/s), fi's creatures per gather and the forces projection. At +20 a time or a death count is expected lower; a value above the +24
figure fails.

### Fifth round's changes (eh, ej, ei and the two edits)

| from | metric | command or source | before | expected |
|---|---|---|---|---|
| eh | Pummel `cast_refused` 215 with an open kick order | run's telemetry | 56 orders in 72 parties | 0 |
| eh, ej | Cleave, Overpower, Execute by the Warrior inside Bladestorm | same | present | 0 |
| eh | Earth Bolts / Healing Breezes completed at 7+ targets | `../i1903eh/readers/ours_casts.py` | 11% / 21% | 5-8% / 15% or less |
| eh | cast start to kick, median; kicked Tender cast to its next | `../i1903eh/README.md` | 0.14 s; 5.17 s | about 1.2 s; about 6.3 s |
| eh | magic damage on the Warrior inside Spell Reflection | same | 14% (replay) | well above; 59% is the replay's upper bound |
| ej | Bladestorm first to last strike; strikes | run's telemetry | 5.65 s | 4.5 s; ten with three stacks |
| ej | main-hand swing Rage, hit / crit | same | 22.7 / 24.9 | 24.3 / 26.5 |
| ej | Mortal Strike casts a minute at 4-6 / 7+ targets outside Bladestorm | `../i1903ej/rates.py` | 2.8 / 1.3-1.9 | above; the replay moves 3% to 8% at the reference's Mortal Strikes |
| ei | Stagger share, melee / bellows, Feast of Misery and magic | run's telemetry | 76% / 80-88% | 69-75% / 40-45% |
| ei | `damage_mult` of trash hits on a level 90 player | same | 0.869 | 1.0 |
| ei | creature misses: trash at level / one above / The Hoardmonger, Nalorakk, Sentinel | same | 5.1% / 4.8% / 0 | 3% / 1.5% / 0 |
| ei | pull sheets before temporary Versatility | `bots stats` | | the reference column above, each within 20 |
| edit | the three drink at -2.5 to -2.0 s and again at the first stand | `Items.consumable.used` rows against the key start | no drink before the key | one each, then one at the stand |

Arms damage is likely to move both ways: no fillers inside Bladestorm (eh), fewer Colossus Smashes (i1903dr's Anger Management),
more Rage a swing (ej).

### Seventh round's changes (ep with eg, eq, et, i1918d)

`DB` and `RUN` as above. The "before" figures come from the runs the branches name, not from this tree.

| from | metric | command or source | before | expected |
|---|---|---|---|---|
| eg | in combat, key start to The Hoardmonger's pull | `cd ../i1903eg && python3 split.py DB RUN` | 0.75 (i1903dd run 5) | 0.85 or more, with the offerings shared |
| eg | loot window + no decision; walk to pack; top-up + healer hold, s | same | 18; 33; 31 | 5 or less; 25 or less; 20 or less |
| eg | wipe seconds and deaths before the boss | same | 30 | not higher |
| eg | `Group.pull.leftover` results | `../i1903eg/README.md` | none | `walk_on` 4-8 per party to the boss, `dead` nine in ten within 5 s, `fight_long` rare |
| ep | offering walk and click, mean s per party | `split.py` | 140 | 66-105 |
| ep | errands by member; uses by result; gates given up | the queries of `../i1903ep/README.md` | | several per party, none by the tank; `used` 12 a finished gate; no `no_spawn_left` |
| eq | Leech 143924 events a minute per player; overheal | `../i1903eq/ours.py DIR` | 1410; 49% | at most 50; well under 49% (retail 10-14%) |
| eq | Vital Flame on 1310088, 1286970, 1287663, 450820 | same | present | none |
| eq | Celestial Fortune after heals; effective per 100 of it and Vital Flame | same | | 40-44%; 6.5-8.5 each, overheal under 50% |
| eq | 1242197 heals per Purifying Brew with Niuzao up; `stagger_cleared` of 325095 | same | none | one per brew, 4.0 times 383701; `pool_after` 0 at each damaging Touch of Death |
| et | keystone rows | the queries of `../i1903et/README.md` | none | forces totals chain (0 breaks), one completion per completed party, penalty rows = death lines |
| i1918d | hops started / ended; `crossed` share; `approach` `released` `no_progress` | `sqlite3 -readonly DB < ../i1918d/crossing.sql` | 59 / 59; 58 of 59; 0 (i1903dn) | equal but for members who died or left; no lower; 0 at the pyres (links 485, 486) |
| i1918d | order rows `kind=cross`, `step=hop` | same | none | issued = landed + missed + expired + cancelled; no member left behind at a pyre |

Leech and the self-heal hooks change what `BotGatherCapacity` learns as `tank_self` / `other_self`: read them beside the
gather-size rows of the trash table.

### Trash and gathers

| from | metric | window | command | before | expected |
|---|---|---|---|---|---|
| dt | creatures per decision, mean, route pulls 1-9 / 10-12 | key start to The Hoardmonger's pull or a party's second wipe | `../i1903cz/capacity2.py DB RUN`, `chosen` | 3.23 / 4.31 (i1903dd run 5) | >= 4.0 / >= 5.0 |
| dt | offerings used; Spirit 11000593 engaged before the boss | same | `Group.gate.pick` / `use`, `Group.pull.engaged` | 498 in 18 of 18 | 479 for 498; 11000593 in at most 3 of 18 |
| dt | last kill of route pulls 1-8, key s, median | same | `../i1903dn/trash17.py DB RUN` | 308 (i1903dn: 262) | 200-250 |
| dt | route pull 12 start, key s, median | same | `../i1903dd/segments.py DB RUN` | 664 | 540-600 |
| dt | route pull 12 to the boss, s, median | same | same | 442 | 340-390 |
| dt | distinct targets damaged a second | same | `mplus-compare audit --window run --pulls 12` | 2.3-2.7 | 3.0-3.5 |
| dt | wipes per party before the boss | same | `../i1903cz/capacity2.py DB RUN` | 0.39 | <= 0.39 |

### The Hoardmonger to Nalorakk (dx)

| metric | window | before | expected |
|---|---|---|---|
| forces at Nalorakk's pull, every route pull dead; creatures of route pull 16 / 18 | key start to Nalorakk's pull | 846 total; 23 / 11 | 801; 15 / 6 |
| g26, g27 and g37 engaged; the g51 pair or the Avatar of Determination walking into a fight | second stretch | | the three not engaged; the patrol joins are to be observed |
| Grizzled Warbringer rider `1311572` | while in reach | not cast | only on the tank, one per 2.0 s, about 0.91M unmitigated; no melee from 245148 |
| Ruthless Totemcaller melee | per 2 s | main hand only | two swings, the second half as large (about 1.04M / 0.52M) |
| first casts | each pull | | inside the ranges of `../i1903dx/README.md`; Pulverize not before 11.9 s, Lightning Bolt every 2.8-4 s when uninterrupted |
| g69 (11000642-645) | its pull | unreachable | engaged on the causeway (z about -27) |

Command: the run's telemetry events (`telemetry <slice>`); the README names no reader for these.

### Restoration Shaman

| from | metric | window | command | before | expected |
|---|---|---|---|---|---|
| dq | endangered episodes with a Healing Wave on that member | key start to first wipe | `../i1903dq/danger.py DB:RUN` | 0.09 (di 0.03, df 0.14) | 0.4 or more |
| dq | Purify Spirit share of casts in endangered seconds | same | same | 0.10 (0.12, 0.12) | 0.05 or less |
| dq | deaths with a Healing Wave on the dying member in 5 s | same | `../i1903dq/deathpicks.py DB:RUN` | 0 of 9 (0/17, 3/57) | a third or more |
| dq | Healing Wave casts a minute | `--window run` | `mplus-compare census --ref 26582959 --window run` | 3.15 | 3.4-4.2 |
| dq | Chain Heal casts a minute | same | same | 4.69 | 4.3-4.7 |
| dq | healing while a member is under 80%, k/s | key start to first wipe | `../i1903dq/healsplit.py DB:RUN` | 299 | not lower |
| dq | healing over all combat, k/s | same | same | 86 | little change |
| dp | Healing Tide Totem: heals of 114942 per cast | whole run | `../i1903dp/fight-check.py DB` | 0 heals on 114 casts (i1903dj) | more than 10 per cast |
| dp | Earth Shield, Earthliving, Spouting Spirits, Tidewaters criticals | whole run | same | 0 of 3178 / 31478 / 231 / 2874 | above 0 |

### The Hoardmonger (du; first pulls only)

| metric | window | command | before | expected |
|---|---|---|---|---|
| atboss to the boss pull | atboss to first pull | `../i1903du/after_atboss.py DB RUN` | median 204 s (140-452), 2 of 18 never pulled | 60-80 s, all pull |
| route trash fought after atboss | same | same | every party | none |
| Feint standing at the hit | second bellow | `../i1903du/our_mitigation.py DB RUN` | 4 of 13 | nearly all |
| Feral personal standing | second bellow | same | 0 of 13 | Survival Instincts in nearly all |
| Cloak of Shadows and Evasion at the first | first bellow | `../i1903dj/defs.py` | 16 of 16 | near 0 |
| Spirit Link Totem at the first | first bellow | `../i1903du/survival_by_coverage.py DB:RUN` | most pulls | only with a member at 25% or less |
| hit after mitigation, Outlaw / Feral | second bellow | `our_mitigation.py DB RUN` | 1002k / 1091k | about 500k / 370k |
| hit after mitigation, Arms / Restoration | second bellow | same | 1073k / 1065k | unchanged |
| deaths with no personal | second bellow | `survival_by_coverage.py DB:RUN` | 75 of 128 | the open risk: Arms and Restoration |
| bellow deaths per pull | whole pull | `../i1903dh/hoard.py` | 1.7 and 2.1 | lower |
| boss health at the wipe, median | whole pull | same | 74.1% and 75.5% | lower |

`atboss` with a target boss kills the bosses before it, so the two atboss rows apply to a party sent to the boss it names. Watch
the first bellow: it loses Spirit Link Totem and the stacked defensives at once.

### Sentinel of Winter (dv; +24)

| metric | window | command | before | expected |
|---|---|---|---|---|
| cast begins from the pull: Torment / Squall / Frostspike / Tempest, then every 63.1 s | each pull | `telemetry <slice> encounter <id> --ref` | 62 s cycle | 7.0 / 13.0 / 25.2 / 50.6, +/-1.5 s |
| per full cycle | each pull | same | | 1 Torment on 3 targets, 1 Squall with 5 impacts, 2 cores, 2 Rimeshatters unless the Tempest's end removes one, 1 Tempest |
| Raging Squall impact hits | each pull | same | | at most 1 in 10 impacts |
| Shattering Frostspike hits | each pull | same | | at most 1 in 20 cores |
| core position | each cast | event log | | 15.0 yd from the boss at 90 degrees, or 11.25 / 7.5 / 3.75 / 0 at the edge |
| Winter's Shroud completed / Rime Detonation | a kill | `telemetry ... encounter` | | 0-3 / 0 |
| Frozen Tempest hits | per player per cast | same | | 9 |
| kill time / deaths | the kill | same | | reference 223.8 s, band to 280 s / 0 |

Unmitigated damage per hit and the party's damage taken: `../i1903dv/README.md`, "Expected numbers at +24".

### Nalorakk (dw; its "before" is Mythic pulls of i1903j, not +24)

| metric | window | before | expected | fails above |
|---|---|---|---|---|
| Spectral Slash share of damage taken | per pull | 14-45% | 5% or less | 10% |
| Spectral Slash applications per party | per pull | 2-8 | 0-1 | 2 |
| Spectral Slash damage events per player | per pull | 2.0-8.8 | 0-1.4 | 2.8 |
| Fury of the War God length, 6 / 12 Echoes | per Fury | 3.1-4.2 s / - | 9.4-11.0 / 15.6-16.9 s | |
| Echoing Fury hits, 6 / 12 Echoes | per Fury | | 6 / 12, no Demoralizing Scream | |
| Echoing Maul hits per Maul | per Maul | | 3, bearers only | |

Commands: `telemetry <slice> encounter <id> --ref`; `../i1903dw/nalorakk.check` holds the log counts for nine Mythic pulls and
needs its counts re-read for a +24 stage.

### Feral Druid and Brewmaster Monk (ds)

| metric | window | command | before | expected |
|---|---|---|---|---|
| fresh 5-point Primal Wrath Rip, last tick | each application | `../i1903ds/durations.py` (arithmetic); `dur2.py` on the cut archive | 7.68 s | 9.6 s (12.48 s inside the pandemic window) |
| Rip and Rake on an enemy with Dreadful Wound | per tick | `../i1903ds/percast.py DB RUN` | x1.166 | x1.08 (lowers our damage) |
| Frantic Frenzy bleed, last tick after the last strike | per cast | `durations.py` | 4.69 s | 5.1-5.5 s by retail; the replay gives 4.2-5.6 s by haste |
| Incarnations inside Tiger's Fury | struck seconds | `../i1903ds/sim.py DB RUN ...` (replay) | 65 of 89, 60 of 68 | all |
| Primal Wrath recasts | per druid | `percast.py DB RUN` | reference 8-11 s apart | about 8 s |
| Touch of Death casts a minute | combat seconds | `../i1903ds/brew.py DB RUN` | 0.07 (reference 0.41) | toward the reference |
| Brewmaster Keg Smash / Purifying Brew a minute (no change meant) | same | same | 14.6 / 10.5 (reference 11.6 / 8.9) | unchanged |

### Shelter and The Winter Squall's ring (i1918b)

One combined party run must show (`../i1918b/README.md`, "What a later party run checks"):

- At The Winter Squall: no `Combat.avoid.hazard` row `what=ground` with spell 1309947 on a member fighting it, in a wind or
  between two; the tank, melee, ranged and healer all inside 10 yd for the fight (reference: median 30.0 s in the ring).
- In a wind during that fight: `Dungeon.shelter.target` with `order` 9, no Harsh Winds 1252825 damage on a member in the ring,
  and the script line `stands in the Harsh Winter ring`.
- Snowdrift 1266178 or Pulverize 1240280 at the Squall: the member leaves the effect, to a spot inside the ring when one is
  free.
- Sheltered gone and Harsh Winds on within 0.25 s of leaving a patch in a wind.
- `Group.controller.order`, kind `shelter`: a re-pick has `replaces` set and reason `hazard`; no member shows a run of them.
- `Dungeon.shelter.target`: `result` picked, wait or none; `via=hazard`, `round`, `hazards`. `Dungeon.shelter.hold`:
  `why=hazard_covers` is a member waiting outside a hazard.
- Bot move rows: no `hazard` / `dungeon_shelter` alternation at 60 ms steps.
- No damage or slow from Snowdrift 1266178 and no Pulverize 1240280 stun on a member holding a shelter.
- Exposed share of winds 2+ against 7.6% (item 1586); the share does not count time inside the Harsh Winter ring.
- Open: members arriving 1-1.8 s after the wind begins.

The rows `../i1918a/README.md` ("Rows a party run compares") lists cover the preparation lane.

### Third round's numbers

Each branch's own estimate, made without the others; the combined run reads them together. The healer trinket, the barrier, the
defensives and the Bloodlust schedule act on the same fights.

| from | metric | window | command | before | expected |
|---|---|---|---|---|---|
| dr | Fatal Flourish, Restless Blades, Palmed Bullets lines | whole run, `Logger.spells.rogue=2`, `Logger.spells.warrior=2` | log read | no live line after the last change | one proc per finisher; a free Dispatch and Coup de Grace count their points; Anger Management once per cast |
| dr | Outlaw and Arms casts per minute at 7+ targets | combat | `../i1903dr/rates_by_targets.py` | `../i1903dr/README.md` | toward the reference; Colossus Smash about every 28 s; Outlaw damage may fall |
| dy | Vessel casts in the 6 s before a Feast, per Feast | each Feast | `../i1903dy/readers/` | 0.002 | 0.1 to 0.3 (reference 0.5) |
| dy | second own defensive on one Feast | each Feast | `rules.py` | 166 in 595 Feasts | at most a fifth of that rate |
| dy | absorbed per member-cast, mean; Feast ticks missed | each Feast | readers | 0.02; 4 to 5% | above 0.05; 0 without Cloak of Shadows |
| dy | deaths per member-cast at a Feast | each Feast | readers | 6.1% | below 4.5% |
| eb | Vessel use 2.5 to 8 s before the second Ravenous Bellow lands | first pulls with it ready | `../i1903eb/vessel_ours.py DB` | 0 in 54 | every such pull, five members shielded |
| eb | hit after mitigation / health lost at the second bellow | first pulls | `../i1903eb/ours_hit.py DB RUN` | Restoration 1065k / 1063k, Arms 1073k / 1067k, Feral 1091k / 1088k, Outlaw 1002k / 962k | 915k / 515k, 310-350k lost, 270k lost, 250k lost |
| eb | Toxic Spores ticks per member at 28 to 61 s | per pull | events | 4.3 | about 1 |
| ec | Rake, Riptide, Earthliving ticks per fresh application, last tick at expiry | whole run | events | 6.83, 6.46, 5.08 | 7.2, 7.1, 5.3; a late Rake refresh (1 s left) runs 13 s |
| ed | first Bloodlust from key start | key start | `Combat.controller.lust_schedule`, `keystone_lust` | 20 of 72 parties later than 45 s | at most 45 s in every party whose first stand is before 40 s |
| ed | fight of 4 or more creatures lasting 25 s that starts with the haste ready and gets none | whole run | same | 50 / 21 / 9 in i1903df 2, 3, i1903dg 2 | none, unless the row says `hold` and the named next pull gets it |
| ed | potions within 10 s of a cast, members with one ready | each cast | events | 3 or more in 53 of 72 first casts | at least 3 |
| ed | second cast on route pulls 16-20; held on The Hoardmonger and Sentinel of Winter | when the exhaustion allows | same | | as named |

dy's Feast replays assume the Spell Reflection row that is not applied. dy's and eb's Vessel figures share one 120 s cooldown.

### Fourth round's numbers

For the same one combined run. The estimates are each branch's own.

| from | metric | window | command or rows | before | expected |
|---|---|---|---|---|---|
| i1918c | `Group.gate.open`, `done`, `failed` | per boss and run | telemetry events | | one per boss and run; `spawns`, `uses`, `s`, `reason` |
| i1918c | `Group.gate.pick`, `use` | per run | telemetry events | | `costs` on each pick; `result` used / refused / gave_up |
| i1918c | `Travel.navlink.cross` / `approach` with `reason=gate`; `Guide.step.done` of the gate boss's step; `Group.lead.regroup` | per run | telemetry events | | no `no_progress` while the gate works; no hold for a member channelling a held use |
| i1918c | `Group.controller.order`, `kind=gate` | per run | telemetry events | none | each `used` row has one `fired` use that lands |
| i1903ee | landed swing before armor and reductions (`original` + `clean`, over `1 - vers_dr` and `taken_auras`) | +24 | `../i1903ee/README.md`, "Numbers for one combined +24 run" | 1.0-1.5 x the creature's swing | the listed values +-2.5% (5-7% lower with the party's debuffs) |
| i1903ee | The Hoardmonger's melee on the tank; other melee; Loa Speaker Nanea's | each pull | same | | 0.69; 0.83-0.97; 1.49 of the earlier rate |
| i1903ee | Fractured Shivercore max health | Sentinel of Winter | events | | 5.66M |
| i1903ef | Restoration damage casts in the 6.9 s before a Feast's first tick, per Feast | each Feast | `../i1903ef/readers/replay2.py` | 1.5 | below 0.2 |
| i1903ef | members without Ancestral Vigor at the first tick; Chain Heal casts 7 to 0 s before | each Feast | `../i1903ef/readers/noav.py` | 4-24%; about 0.1 | below 5%; 0.7 or more |
| i1903ef | age of a curse when Remove Corruption takes it, median | whole run | `curse` rows of `Combat.dispel` | 15.8 s | below 9 s |
| trinket edit | the healer's trinket uses in an encounter boss's pull | each boss pull | cast events | | only 2.5 to 8 s before a raid damage window |

i1903ee lowers melee damage and i1903ef adds healing casts and casts no damage before a Feast, so the earlier rows on tank
damage taken, healing and the Restoration Shaman's casts read both changes together. The gather capacity's learned incoming
damage comes from the larger swings until new fights replace it.

### Eighth round's numbers

For the same one combined run. `DB` is its telemetry database. The full tables: `../i1903er/README.md`, `../i1903ey/README.md`.

| from | metric | command or source | before | expected |
|---|---|---|---|---|
| er | Bladestorm first to last strike p50; strikes per cast | `../i1903er/ours.py DB`, `bladestorm-share.py DB` | 5.65-5.67 s; mean 10.4-10.7, up to 15 | about 4.5 s; 10 the most frequent, none above (supersedes ej's row) |
| er | Spinning Crane Kick hit distance p50 | `../i1903er/ours.py DB` | 500 ms | below 500 ms, four hits |
| er | Killing Spree strike distance p50; span / period | same | 413 ms; 6.97-6.98 | about 310 ms; 7. Far below that, haste counts twice |
| ew | The Hoardmonger's first Ravenous Bellow | `cooldown_plan` rows | | `what=fresh`; the raid cooldowns go to the second |
| ew | the Feral's damage potion | `Items.consumable.used` rows | drunk ahead of the held Bloodlust | with the Bloodlust |
| ey | raid damage windows planned for driver 1297792 | `select count(*) from event where type='cooldown_plan' and json_extract(payload,'$.driver')=1297792` | 0 | above 0; Spirit Link or Healing Tide Totem at one of the first three Onslaughts |
| ey | predicted hits by driver | `select json_extract(payload,'$.driver_spell'), count(*) from event where type='defensive_hit' group by 1` | 1297797 only | also 1242887 and 1297793 or 1297792; 1235656 or 1235658 at the Sentinel |
| ey | Feint standing at an Onslaught; Bear Form, Barkskin or Survival Instincts at a mark on the Feral | auras on the 1297793 / 1242887 rows | | most; all |
| ey | Forceful Slam on a member other than the tank | `Server.log`, `Forceful Slam 1297797 at .* hits [2-5]` | 3 of 16 | 0 |
| edit | a boss's first pull with nothing learned: windows `fresh` and raid cooldowns taken | `cooldown_plan` rows (`weight`, `projected`) | | the weight close to the hit the member then takes |

### Sixth round's numbers

For the same one combined run. Each branch's own estimate or replay, made without the others; its README names the readers.

| from | metric | command or source | before | expected |
|---|---|---|---|---|
| el | Unseen Blade a minute (Thousand Cuts) | run's telemetry | | near 10; one 256171 per Adrenaline Rush 13750 |
| el | rune heals 1263002, 1287665, 1287908 | same | base 6153 | a third |
| el | `unshift` rows and Heart of the Wild's Wild Growth 48438 heals (Feral) | `Combat.rotation.cast` | none | present; the reference healed 2.5M a use, 1.0M effective, ten uses |
| el | damage taken by the Feral and the Outlaw | run's telemetry | | 4% and 5% less (aura type 269); the Feral has 15% less maximum health outside Ursine Vigor's window |
| el, ek | Recuperator, Pain and Gain heals; Niuzao at a boss | same; `../i1903ek/phase.py brew DB` | none; 0 s | present; above 0 |
| ek | Venomfang Burst, Void Eruption, Perfected Guillotine during Bladestorm | `../i1903ek/bladestorm.py DB` | 0 a minute | above 0 |
| ek | Deep Wounds tick | `../i1903ek/rolling.py DB` | 4.97k | about 7.4k (estimated with ek's carry formula, not the one here) |
| ek | Unseen Slash tick in / out of Incarnation | `../i1903ek/perhit.py feral DB` | 48.0k / 26.7k | 28k / 21k |
| ek | Frantic Frenzy tick in / out | same | 26.5k / 15.9k | toward 35k / 24k |
| ek | Empty Barrel, Keg Smash casts a minute | `../i1903ek/boss.py one hoard 24 DB` | 10.7, 14.9 | about 3.5, 10 |
| ek | damage alive per spec | same | `../i1903ek/README.md` | Arms and Outlaw above 0.95 |
| en | trash, farthest member >35 / >40 yd | `../i1903en/readers/party.py NAME` | 15-19% / 4.5-8% | below 10% / 3.5% |
| en | boss: tank yd median; farthest >40 | same | 29; 24.4% | below 20; below 10% |
| en | `use` hops timed out for combat; healer stand moves `inside_band` | same | 1-81; 0-68 | 0; 0 |
| en | casting or on the global cooldown, trash | same | 0.86-0.90 | not below 0.85 |
| em | Effigy distance from the Spirit at the summon; summon to first cast bar | `../i1903em/readers/check.py DB` | 0.7 yd; 0.0 s | 11-12 yd; 2.0-2.1 s |
| em | Effigy life median / p90; finished casts each | same | 6.4-7.4 / 23-34 s; 1.9-3.1 | 8-10 / below 33 s; about 1 |
| em | Feasts with 2+ finished casts in the 25 s before | same | 7-23% | about 12% |
| eo | the incense: `at=fetch`, then `used` | `Group.boon` rows | | used within 40 s of the kill, route pull 16 in between |
| eo | out of combat: valley to the Sentinel pull; Heart of Rage to Nalorakk | `../i1903eo/ours_rest.py DB RUN --level 24` | | 110-140 s; 105 s or less |
| eo | Nanea's defeat to the Nalorakk pull | `prepull` rows | | `started`, 25-26 s |
| eo | the key's completion | `observe <slice> logs --grep 'Mythic\+'` | | completion line, forces 729 or more |
| edit | the Brewmaster's potions | `Items.consumable.used` rows against the key start | Light's Potential before the key | Liquid Luster at -2.5 to -2.0 s, Light's Potential at the first stand after 27 s |
| edit | Lava Burst casts a minute (Restoration) | run's telemetry | 1.0 | toward the reference's 5.0 |

## Ninth round

Merged after those, in this order, one merge commit each:

| branch | source head | what it holds |
|---|---|---|
| `slice/i1903ev` | 16735dbd8ac | Spoiled Supplies in three waves predicted ahead; a front arc hits inside the caster's body; Spell Reflection and Feint at the first hit |
| `slice/i1903es` | 84ceab0b5f3 | a taunt selects the victim at once; Restoration: no Astral Shift at each stand, a healing potion ahead of a deadly hit |
| `slice/i1903fa` | d37e3a8f3f3 | normal and heroic melee of 241812 and 245143, the healers' hold clock, a boss picked again after a wipe, the Raging Squall reach row |
| `slice/i1903ex` | f8ea86c6472 | the next route pull brought to a running fight |
| `slice/i1903ez` | de58f0b7269 | Feral Energy: Clearcasting stacks, free bites, bite Energy in Incarnation |
| `slice/i1903fb` | 2620b20f444 | learned enemy damage without the keystone's damage factor; the estimate takes the member's own reductions |

### Conflicts and choices

| point | settled |
|---|---|
| `UpcomingCast`, `AppendBossCast`, `fillTargets` (ev, ey) | both: `Unit`, `Hits`, `DamageShare` and `Targets`; each declared hit carries the cast's `Targets` |
| `tests/game/BotHazardEscape.cpp` (ev, ey) | both test cases |
| `BotRecoveryOrders::PlanRun` (fa) | fa's `NoteResume(controller, voice, run)`, then this tree's close-in clock and pull approach |
| `BotDungeonMgrPuller.cpp`, `BotPrepOrders.cpp` (ex, older base) | the crossing is asked of `BotCrossOrders::IsCrossing`; `run.Pull.OverlapPull` added |
| fb's characters migration | `2026_12_21_07_...` (`_06` is the gate stage's id; fb's README names `_06`) |
| `BotRotationMgrCooldownOrders.cpp` (fb against eeae5f0b8cc) | fb's: `EstimateHitDamage` directly and `ScriptShareLeft` for the declared share; `TakenHitDamage` is gone. No caller applies a reduction to `EstimateHitDamage`'s result (the two `CalcArmorReducedDamage` calls beside it are melee swings from weapon damage) |
| rotation SQL | one side at each merge, regenerated once at the end |
| `bot_boss_event_cast` and both guide SQL files | compiled again from the merged sources: no difference (the guide headers' source paths aside) |
| world `2026_12_21_20` (ez) | free here |

ev and ey or ew share no planner code: ev changes neither `BotCooldownPlanner` nor `BotRotationMgrCooldownOrders.cpp`, and its
Spoiled Supplies waves are no raid cooldown window (no guide rule names the spell). The Hoardmonger's melee SQL (fa) writes the
difficulty 0 rows only; ev writes no creature row.

### Edits

- `NoteResume` drops the overlap state (`Pull.Leftover`, `LeftoverSinceMs`, `OverlapPull`, `OverlapPulls`, the party's leftover
  samples, `OverlapAskMs`, `OverlapRetryMs`). `UpdateLeftover` already ends an overlap while a wipe or recovery runs; the resume
  leaves nothing whatever the order of the two.
- `264_restoration.dsl`: the potion row ahead of a deadly hit reads a loss that does not count Astral Shift, so both were spent on
  one hit. With Astral Shift up the loss must be deadly through its 40 percent. `_shared/recovery.dsl`'s potion below 25 percent
  health is unchanged.
- A party-wide hit read from spell data or from a declared cast is weighed on a living member on the policy member's map that is
  not the tank (`BotCooldownPlan::PartyHitMember`, one test case), else on the policy member. The learned path is unchanged.
- `Bot.Dungeon.OverlapPullYards = 80` with its comment block is in the slice's `bots.conf`.

Open: a damage reduction that ends before the hit still lowers the window's weight. `DamageTakenBy` reads the member's auras
through the core's modifier functions, which have no time argument; leaving out ending auras means undoing each aura type by hand.

### Added source lines of the six branches that are not in this tree

Lines of each branch's diff that the tree lacks are: the three call lines of ev that are joined with ey's parameters; es's potion
row (edited) and the gate, boon and nav-link lines of the older base it carries, since replaced by i1918d and ep; the same boon
fetch and nav-link lines in fa's and fb's older base; ex's two crossing calls (renamed) and lines of its older base since
replaced; fb's one declared-share line (the weigher). ez: none.

### Checks

C++ and SQL at e5ea3e44647 (the later commits are evidence).

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903ea` | builds, boots, `running revision ok` |
| `tests/run-offline-tests.sh /tmp/i1903ea-t11` (new directory) | 737983 assertions in 470 cases pass |
| `tools/tests/{rotation-dsl-tree,dslcheck-pool,dslcheck-siblings,dslview-kits}.py`, `dslcheck.py --check-engine` | pass |
| `tools/tests/bot-state-teardown.py --ref slice/i1903ea` / `bot-event-log-schema.py --ref slice/i1903ea` | 0 findings / schema unchanged |
| `compile_dsl.py --verify-migrations` / `--check-spells` | all 54 rows / 13 no-owner findings, as before |
| `er`, `ey`, `ev`, `dp`, `dr`, `dt`, `dv`, `dx`, `eb`, `ee`, `ej`, `el`, `i1918b` checks, `sixth-round.check`, `ninth-round.check` | 5/5, 4/4, 3/3, 9/9, 10/10, 6/6, 10/10, 19/19, 8/8, 4/4, 7/7, 12/12, 5/5, 9/9, 6/6 |
| `bots navlinks reload` | the links and the 2 gates (241812, 257361) |
| `DBErrors.log` against the previous round's last boot | only `couldn't load path` with other GUIDs |
| failed `Validate()` lines | 53 |
| `wow-sql-migration check --stack i1903ea` | ok, 0 pending |
| `den-key24.stage` | 66 lines, 66 ok, 0 failed; bots deleted afterwards |

## Ninth round's numbers

For the one combined party run; it stages `docs/evidence/i1903ea/den-key20.stage` (its parties are `den-key24.stage`'s: each
member also carries three healing potions 271884). The earlier rounds' tables stand except where a row here names the same metric.
`DB` and `RUN` as above.

| from | metric | command or source | before | expected |
|---|---|---|---|---|
| ev | most throws on one member in a Spoiled Supplies channel | `../i1903ev/throws_ours.py DB:RUN` | 5 | 3 |
| ev | first pulls with a death in the first channel; deaths at the second bellow | `../i1903ev/deaths.py DB:RUN --first`, `replay_bellow.py DB:RUN` | 12 of 24; 24 | 4 of 24 or fewer; 5 or fewer |
| ev | Earthshatter Slam hits; Spell Reflection, Crimson Vial, health potion uses | `../i1903ev/ours_abilities.py`, `window_ours.py` | 4; 0 | 0; one or more a pull |
| es | healer deaths per party | `../i1903es/README.md`, "Numbers for one later party run" | 1.3 | lower |
| es | Provokes whose creature next swung at another member; healer potion uses; Astral Shift casts that met under 0.3 of maximum health | same | 108 of 594; 0; 125 of 573 | only swings within ms of the taunt; above 0; fewer |
| ex | `Group.pull.leftover` rows by result | `../i1903ex/README.md`, "What one combined party run can check" | none | several `overlap` a party, most followed by `joined`; many `no_pull` means the pull does not open |
| ex | deaths within 30 s of a `joined` row | the same rows against the death rows | - | not more per pull than without; else set `Bot.Dungeon.OverlapPullYards = 0` |
| ex | The Hoardmonger pulled, mean s; route pull 12 cleared; from there to the boss | `../i1903ex/clock.py`, `after12.py` | 1198; 712; 374 | 590-865; 384-526; 206-338 (replaces dt's and eg's time rows) |
| ex | Spirits 11000593 / 11000565 engaged, of 18 parties | same README | 18 / 13 | at most 3 / fewer |
| ez | free bite Energy step; paid bite in Incarnation; Clearcasting stacks lost a minute; free Shreds an auto-attack | `../i1903ez/energy.py`, `clearcasting.py` | -25; -33; 2.6-3.2; 0.112 | +10; -28; 0.1 or less; 0.125-0.13 |
| ez | Shreds and Swipes a minute outside Incarnation | `energy.py budget DB` | 22.4 | about 25.5 |
| fb | one stored value per keystone level; estimate against store with no defensive up | `../i1903fb/README.md` | - | equal within 15%; 0.75-1.33 |
| fa | after a boss wipe; a healer hold cut off by an attack | `recover`, `prepull`, `healer_hold` rows | no countdown; old clock | `prepull` `started` on the same boss; a full 45 s |

Read together: ex raises the damage taken at once, ev and es add healing the healer can give ahead, and fb makes unlearned hits
read about a quarter lower than before, so externals and raid cooldowns ordered from spell data are ordered later. Deaths and
`cooldown_plan` weights are the rows that show it.


## Tenth round

Offline: no party, no wave. Merged after those, in this order, one merge commit each:

| branch | source head | what it holds |
|---|---|---|
| `slice/i1903fc` | 64f18d960c8 | The Hoardmonger's one energy cycle; `HeldForWindow` keeps the last defensive for a larger window; the party tank takes near mushrooms; Feral Bear Form and Frenzied Regeneration rows |
| `slice/i1903eu` | cf973aa8d3c | damage dealers strike the creature with the most health; Fervor of Battle's Heroic Strike; three target limits; `BotGatherCapacity` with major cooldowns |

### Conflicts and choices

The only textual conflict of either merge is the generated rotation SQL, regenerated at the end from the `.dsl` files. eu's
`2026_12_21_17_world_talent_procs_limited_to_their_source.sql` is the tree's file byte for byte. eu's older i1903ea and el lines
(`Unit.cpp`, `spell_druid.cpp`, `spell_rogue.cpp`, `spell_monk.cpp`) leave the tree as it was.

| point | settled |
|---|---|
| eu's `BurstPlan` against ex's `ProjectBeside`, which zeroes `DrawSec` on its model copy | the cooldowns' readiness is asked `fit.DrawSec` from now (the stand of the pack brought over), and `BurstPlan::StandSec` starts them there; before the stand the fitted curve holds |
| eu's pack and chain focus while ex's `Pull.Leftover` is set | `BotDungeonMgr::LeftoverRuns`: neither `PackFocusTank`'s pick nor the chain health switch moves a member off what it fights. It holds for an overlap and for a walk-on leftover. `ChainStackSwitch` is unchanged: it applies from a chained gather's stand on |
| `103_feral.dsl` | the three Bear Form rows each ask `not has_aura(5487)`, `not has_aura(22812)` and `not has_aura(61336)`, so one hit gives one shift; Frenzied Regeneration follows in Bear Form; the Rake or Cat Form row returns on the next global cooldown, which ends after the 1.4 s the Bear rows look ahead. ez's, ey's and ew's rows ask no form |
| `ScriptedCreature.h` `UpcomingCast` | fc's slam (`Target::Victim`) and ev's waves are both declared; the generated boss event SQL holds no `boss_the_hoardmonger` event 3 row |

### Corrections to the ninth round

**A cast's hit is weighed on the member it is aimed at** (`BotCooldownPlan::HitMember`, two test cases): the boss's victim for a
`Target::Victim` cast (declared or from the `EventMap`) and the unit for `cast.Unit`, the barrier share with it. A hit on the party,
or one whose aimed member is dead, is weighed on a living member that is not the tank.

**What `projected_loss_pct` counts** (`BotRotationMgr::ProjectedHealthPct`): the larger of the last window's damage rate and the hits
due. Astral Shift in each:

| term | takes a standing Astral Shift off |
|---|---|
| cast, tick or swing read from spell or weapon data (`EstimateHitDamage`, `DamageTakenBy`) | yes, as it stands when read (a timeline entry: when built) |
| periodic damage of an aura on the member, read from the aura's amount | yes |
| periodic trigger ticks and casts whose hit is learned (`Learned`, `LearnedCast`, the learned swing) | no: the average holds whatever stood when it was learned |
| swings of the path without a timeline (weapon average after armor) | no |
| the window's damage rate | only for the part of the window it stood |

The potion row of `264_restoration.dsl` no longer asks a larger loss with Astral Shift up: the old clause took the 40 percent twice off
a hit read from data, and the potion then waited for a loss 1.67 times the health left. The row is now right for data and periodic
hits; for a learned hit the potion may come with Astral Shift on one hit that Astral Shift alone would have carried.

**Open: one rule for a standing reduction.** The learned store does not record the reductions a hit was taken with
(`OnEnemyDamage` stores the amount and the keystone factor), so applying the member's reductions to a learned hit takes a
permanent one twice; `EstimateHitDamage` has no time argument, so a reduction that ends before the hit is counted; and the cooldown
planner reads the same estimate for windows tens of seconds ahead. A general rule needs the learned rows to hold the hit without the
victim's damage taken auras (a new column or a reset of the rows) and the hit's time passed to the estimate.

### Evidence files of other slices that a merge outdates

| file | outdated |
|---|---|
| `../i1903fb/README.md` | its characters migration is `2026_12_21_07` here, not `_06` |
| `../i1903es/README.md` | the potion row no longer depends on Astral Shift |
| `../i1903eu/README.md` | the focus and gather numbers are without ex's overlap: no pack focus while a leftover runs, and a pack brought over gets its cooldowns at its stand |

### Checks

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903ea` at 302f6435104 (the last C++ and SQL commit) | builds, boots, `running revision ok` |
| `tests/run-offline-tests.sh /tmp/i1903ea-t12` | 738000 assertions in 473 cases pass |
| `tools/tests/{rotation-dsl-tree,dslcheck-pool,dslcheck-siblings,dslview-kits}.py` with `SRC` the slice tree, `dslcheck.py --check-engine` | pass |
| `bot-state-teardown.py --ref slice/i1903ea` / `bot-event-log-schema.py --ref slice/i1903ea` | 0 findings / schema unchanged |
| `compile_dsl.py --verify-migrations` / `--check-spells` | all 54 rows / 13 no-owner findings, as before |
| `compile_boss_events.py --check`; both guide SQL files compiled from `guides/` | current; no difference outside comments |
| `er`, `ey`, `ev`, `dp`, `dr`, `dt`, `dv`, `dx`, `eb`, `ee`, `ej`, `el`, `i1918b`, `fc` checks, `sixth-round`, `ninth-round`, `tenth-round` | 5/5, 4/4, 3/3, 9/9, 10/10, 6/6, 10/10, 19/19, 8/8, 4/4, 7/7, 12/12, 5/5, 4/4, 9/9, 6/6, 5/5 |
| `ninth-round.check` line 4 | asks the new potion row |
| `bots navlinks reload` | the links and the 2 gates (241812, 257361) |
| `DBErrors.log` against the previous round's last boot | only `couldn't load path` with other GUIDs |
| failed `Validate()` lines | 53 |
| `wow-sql-migration check --stack i1903ea` | ok, 0 pending |
| `den-key24.stage` | 66 lines, 66 ok, 0 failed; bots deleted afterwards |

The builder has no check of the overlap changes beyond the build: `LeftoverRuns` and the stand second need a party run.

## Tenth round's numbers

For the one combined party run, with `den-key20.stage`. The ninth round's table and the earlier rounds' tables stand except where a
row here names the same metric.

| from | metric | command or source | before | expected |
|---|---|---|---|---|
| fc | Bellow cast starts apart, and after Spoiled Supplies | `observe <slice> logs --grep 'Hoardmonger.*(Bellow\|Slam\|Spoiled Supplies)'` | - | 40.1 s; 15.8 s |
| fc | the tank's share of mushroom soaks; knockbacks; pile margin | `../i1903fc/ours_soaks.py`, `knockback.py`, `pile_margin.py` on `DB:RUN` | see `../i1903fc/README.md` | the tank about 40% |
| fc | Feral: Bear Form and Frenzied Regeneration within 1.4 s before a hit; Survival Instincts | the Feral's casts | none | at bellow 2, not at the first Spoiled Supplies |
| eu | combat seconds with 1-2 alive before the boss | `../i1903eu/focus.py` with the run in `ARCH` of `pack_lib.py` | 43-54% | lower |
| eu | strikes' health over the pack's mean, Outlaw / Arms | the same | 0.93 / 0.99 | above 1.0 |
| eu | target reasons `chain_most_health`, `pack_most_health` | `../i1903eu/target_reasons.py` | 0 | present, none between a `leftover` `overlap` row and its `joined` row |
| eu | Fervor of Battle strikes that are Heroic Strike; damage held at the threat ceiling | `../i1903eu/heroic.py`, `holds.py` | 0%; 2-6% of combat | about 40%; not above |

## Eleventh round

Offline: no party, no wave. Merged after those, in this order, one merge commit each:

| branch | source head | what it holds |
|---|---|---|
| `slice/i1903fe` | cef8072e03f | `tank_at`: the tank holds a boss at a guide spot by health or before a cast (Sentinel of Winter, The Hoardmonger); with i1903ey |
| `slice/i1903ff` | 167c32c28b5 | the walk waits for an off-route patrol, a use that calls a creature during a draw, the carried pack gathered for a gate's last uses, guarded spawns last, the overlap's choice as pure rules; on i1903ex |

### Conflicts and choices

| point | settled |
|---|---|
| rotation SQL and the guide SQL `2026_12_21_04` (fe) | regenerated at the end from the `.dsl` files and `guides/` |
| `BotPrepOrders.cpp` (ff, older base) | the only textual conflict is an include; ff's `NextBeside` over the pure rules is taken. The tree's `NextBeside` did not differ from ex's, `NoteResume` still drops the overlap state and the overlap ask still asks `BotCrossOrders::IsCrossing` |
| `BotGateOrders.cpp`, `BotCarryOrders.cpp` (ff) | merged without conflict; an errand's `Busy` still asks `IsCrossing` |
| tank movement order (`BotAI::UpdateCombatPosture`, fe) | soak order, encounter tank stand, boss's home, cover hold, `tank_at`, pair stand, then the pull and gather spots; `tank_at` itself yields to a shelter spot. fc's mushroom touches stay ahead of the spot |
| `boss_the_hoardmonger.cpp` | fc's file unchanged by fe; fe's two 241812 lines are by health only and read no `EventMap` |
| guide | `den-of-nalorakk.guide.diff` is i1903fe's (it holds ey's lines). **Open:** i1903ff's line with spawns 11000553, 11000558 and 11000566 in route pull 13 is not taken; run i1903fk decides on it |

### The kill projection counts arrivals

`BotGatherSim::Simulate` (`BotGatherSim.h`, moved out of `BotGatherCapacity.cpp`) counts a creature (alive, damage share, focus)
from `Target::ArriveSec`, and the fight is not killed while one has yet to arrive. Its t = 0 is the model's draw after the first
creature fights (`fromSec = fit.DrawSec`); `ArriveSec` is measured from the first creature fighting. So a patrol joiner of a
gather counts from `ArriveSec - DrawSec`, and a pack brought to a running fight (`ProjectBeside`, model draw 0) from `fit.DrawSec`.
`BurstPlan::StandSec` and the readiness asked `fit.DrawSec` from now are unchanged. With nothing fighting (ff's `Opens` through
`FitsBeside`) the projected kill starts with the draw, and the cooldowns start at the stand. `DamageStart` (the `proj_damage`
field) is the damage when the most creatures first stand. Four test cases, `tests/game/BotGatherSim.cpp`.

The stepped survival fight is unchanged. In it the party's damage on a brought pack starts at `DrawSec`, unscaled by the kill
margin, and the pack hits no one before that. ff's `carry-fit.txt` numbers were computed without this code.

### Landing list

| file | for |
|---|---|
| `docs/evidence/i1903ea/compile_dungeon_guide.tank_at.patch.txt` | root `tools/dungeon-guide/`: the `tank_at` grammar, its README and tests; needed to compile the guide |
| `docs/evidence/i1903ea/den-of-nalorakk.guide.diff` | root `dungeon_guides/den-of-nalorakk.guide`; the result is `guides/den-of-nalorakk.guide` (sha256 5965f445aadd) |

Both pass `git apply --check` on the root repository. With both applied on a copy, `tools/dungeon-guide/tests` pass 146 of 146.
They land together. `carry-from-afar.patch.txt` of i1903fe is not applied (never built). The live conf keys are those of the
earlier rounds.

### Checks

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903ea` at 5eeab47c0f2 (the last C++ and SQL commit) | builds, boots, `running revision ok` |
| `tests/run-offline-tests.sh /tmp/i1903ea-t13` in the builder | 738092 assertions in 490 cases pass |
| `tools/tests/{rotation-dsl-tree,dslcheck-pool,dslcheck-siblings,dslview-kits}.py`, `dslcheck.py --check-engine` | pass |
| `bot-state-teardown.py --ref slice/i1903ea` / `bot-event-log-schema.py --ref slice/i1903ea` | 0 findings / schema unchanged |
| `compile_dsl.py --verify-migrations` / `--check-spells` | all 54 rows / 13 no-owner findings, as before |
| `compile_boss_events.py --check`; guide SQL files compiled with the patched compiler | current; neither guide SQL file differs from fe's merged copy (the header's source paths aside) |
| `er`, `ey`, `ev`, `dp`, `dr`, `dt`, `dv`, `dx`, `eb`, `ee`, `ej`, `el`, `i1918b`, `fc`, `fe` checks, `sixth-round`, `ninth-round`, `tenth-round` | 5/5, 4/4, 3/3, 9/9, 10/10, 6/6, 10/10, 19/19, 8/8, 4/4, 7/7, 12/12, 5/5, 4/4, 7/7, 9/9, 6/6, 5/5 |
| ff's boot checks: `Missing name`, failed `Validate()` lines, `wow-sql-migration check` | 0, 53, ok with 0 pending |
| `bots navlinks reload` | the links and the 2 gates (241812, 257361) |
| `DBErrors.log` against the tenth round's last boot | only `couldn't load path` with other GUIDs |
| `den-key24.stage` | 66 lines, 66 ok, 0 failed; bots deleted afterwards |

The builder has no check of the merged behaviour beyond build, boot and unit tests: `tank_at`, the patrol wait and the carried
pack's gather need a party run.

## Eleventh round's numbers

For the one combined party run, with `docs/evidence/i1903ea/den-key20.stage` and both landing files compiled in. The earlier
rounds' tables stand except where a row here names the same metric.

| from | metric | command or source | before | expected |
|---|---|---|---|---|
| fe | tank at the wall at Frostspike; boss at the wall then | the query of `../i1903fe/README.md` | - | `spot_yd` at most 2 in 8 of 10 casts; `boss_y` above -5187 |
| fe | a Shivercore within 8 yd of the boss; `tank_at` rows with `hazard` true | same | - | 1 of 2 per Frostspike; under 10% |
| fe | The Hoardmonger's piles in pulls that reach 70% | `Server.log`, `leaps to the ... Pile` | - | bone, then meat |
| fe | tank deaths at Sentinel of Winter | `encounter_death` | - | 0 |
| ff | The Hoardmonger pulled; route pull 12 to the boss, s | `../i1903ex/after12.py DB RUN` | 1105; 374 | 540-865; 153-338 (replaces ex's row) |
| ff | parties that engage 11000565 / 11000593, of 18 | `../i1903ff/README.md` | 13 / 18 | at most 9 / at most 1 |
| ff | `patrol_pass` rows and their longest wait | same | none | a few a party, none over 20 s |
| ff | the Berry Bush's use after the key start | same | after the route | under 60 s |
| ff | `Group.pull.carry` rows of the opening gather | same | none | `boss_opening`, `gather`, `boss_ready`, `boss_pulled`; `boss_pull_failed` means the gate was too slow |

Read together: ff's carried packs reach The Hoardmonger while fe's `tank_at` lines move the tank to (4253,-5249); what the packs
do to the tank there was computed by neither.

## Twelfth round

Offline: no party, no wave. Merged after those, in this order, one merge commit each:

| branch | source head | what it holds |
|---|---|---|
| `slice/i1903fd` | 971bd55785e | dispel gates see an enemy's enrage; Soothe 2908 and Shiv 5938 rows; Fortifying Brew at half health outside a gather |
| `slice/i1903fi` | 7a83c587669 | the projected fight free of units, the spike line, own healing from damage dealt, `HealingSeen`, strikes on a creature whose spike takes a whole pool |

### Conflicts and choices

| point | settled |
|---|---|
| `103_feral.dsl` (fd) | Soothe follows the Bear Form 5487 and Frenzied Regeneration 22842 rows: a hit due within 1.4 s goes first |
| rotation SQL | regenerated from the `.dsl` files; no `.dsl` file changed after fd's merge |
| `BotGatherSim.h` and `BotGatherProjection.h` | one header, `BotGatherProjection.h`; `BotGatherSim.h` and its test file are gone, their four cases moved |
| the clock | second 0 is the first creature of the gather fighting. `Simulate` and `Step` walk one loop (`Walk`), so their kill times differ by the margin alone. `Fight::Margin` is `KILL_MARGIN`; the test sets 1 and gets one kill time for a drawn gather and for one brought to a running fight |
| `BurstPlan::StandSec` | no longer a field: the stand is `Fight::DrawSec`, and `At` takes the seconds since it (negative: the fitted curve). Behaviour as in the tenth round; after the first 20 s fi's mean share, no second burst |
| Bloodlust in a pack brought over | runs from the stand, as the cooldowns do; the eleventh round ran it from the choice |
| a pack brought to a running fight | `Target::Drawn` is false for what the party already fights: in reach from second 0 at full rates, its first spike not ahead (`SpikeFromSec` 0). `DRAW_TANK_SHARE` and `DRAW_OWN_SHARE` apply to the brought creatures only. These hit from their arrival; before, from the stand |
| `ProjectBeside` | takes `drawn` and leaves the arrivals of the tank's walk; the members start at the health they have (`Body::Pool`). The tank's way to the first brought pack is not counted (second 0 is that pack fighting) |
| callers | `Choose` gives `drawn`. `FitsBeside` gives the learned model for its one set of creatures, all arriving at 0. With nothing fighting (`BotCarryOrders`, `Opens`) it is an ordinary gather from the members' health now. `Forecast` is an ordinary gather |
| learning | `TankSec` counts the draw's share only for creatures that were not already fighting at the choice (`Decision::Beside`), as the projection does |
| `BotAIAssist.cpp` | fi's lethal-first order inside eu's picks. `LeftoverRuns` still gates both the chain switch and the pack focus, so a lethal creature does not move a member off a left fight either |

### Healing per member of the cooldown plan

`BotCooldownPlan::MemberHealPerSec` read 56k a member at the old capacity (153k) and would read 89k at fi's 245k. Two changes:

- The member's own healing is the projection's (`OwnHealing` at one creature, `BotGatherCapacity::OthersOwnHealing`), not a share of
  its loss, which the merged projection no longer uses. At the median party it is 245 / 5 + 108 / 4 = **76k**. The +24 reference's members
  other than the tank received 65k each in its first gather (`../i1903fi/README.md`), so 76k is still on the high side.
- A window's damage is set against the healing that arrives while its hits land (`UpcomingWindow::DamageMs`, from the declared
  hits and their interval; an `EventMap` window has none and counts its whole length, over which its weight is computed).

| decision | at 56k | at 89k | right? | now |
|---|---|---|---|---|
| `Fresh`, Overwhelming Onslaught 1297792 as Nalorakk's first raid damage window: 1445k in 2 s, window 4 s, mean health 1152k | takes a raid cooldown (1376k held) | none (1508k held) | **no: the low number was the reserve** | takes one (1304k held; still so up to 146k a member) |
| `Fresh`, first Ravenous Bellow, learned 1.69-2.06M over 10 s, meant to be met at full health | fresh up to 1.71M | up to 2.04M | yes | up to 1.91M |
| `Need` 2 and the order of the later windows | full health again after 21 s | 13 s | yes: The Hoardmonger's bellows are 40 s apart, Nalorakk's Onslaughts 25 s | 15 s |
| `defensive_held` (`HeldForWindow`) | | a hurt member is projected healthier at the window, so its defensive is held less often | yes | between |
| `PlanDefensiveOrders`, windows within 6 s | | up to 0.2M more health at the hit: fewer defensive orders for a hurt member | only while the healer can give it to all at once, which is what the number means | up to 0.12M more than at 56k |

### Replay and clock with the merged header

`../i1903fi/replay.py` gives fi's numbers unchanged, line for line (`../i1903fi/replay.txt`): recorded gathers hold no running fight.
`../i1903fi/clock.py` as written gives `clock.txt` unchanged too. `gather_values.py` runs the same simulation with the server's
running-fight rule (`gather-values.txt`):

| | clean | 1-2 deaths | lost | 8+ clean | 8+ lost | route pull 12 dead with the overlap, s |
|---|---|---|---|---|---|---|
| fi | 737/755 | 76/92 | 51/91 | 33/33 | 13/37 | 370 (320-444) |
| merged | 737/755 | 76/92 | 51/91 | 33/33 | 13/37 | 382 (340-446) |

### One stricter value

**The condition is not met at the server's own values: the projected boss pull is 619 s (551-709), so its 90th percentile is 71 s over
638 s before anything is made stricter.** The boss pull is route pull 12's second plus i1903ff's 153-338 s (middle 210, drawn as a triangle,
independent). With the middle 210 s for every party the 90th percentile is 656 s, also over. The median is under by 19 s. No value is applied.

Seconds are medians over the same 100 drawn parties. "Lost removed" counts of the 51 allowed lost gathers, "clean refused" of the 737 allowed clean ones.

| value | lost removed | of them 8+ | clean refused | route pull 12, median s more | boss pull median (90th) |
|---|---|---|---|---|---|
| server | 0 | 0 | 0 | 0 | 619 (709) |
| healing seed 225k | 7 | 2 | 8 | 8 | 626 (717) |
| spike line x 1.03 | 7 | 2 | 7 | 10 | 626 (717) |
| healing seed 204k | 8 | 2 | 12 | 14 | 632 (727) |
| spike line x 1.05 | 8 | 2 | 10 | 15 | 631 (724) |
| healing seed 180k | 12 | 2 | 33 | 22 | 644 (747) |
| spike line x 1.1 | 13 | 2 | 51 | 24 | 646 (745) |
| spike line x 1.15 | 20 | 2 | 90 | 26 | 654 (760) |
| healing seed 153k | 18 | 2 | 79 | 36 | 657 (764) |
| at most 12 or 14 creatures | 0 | 0 | 0 | 16, 4 | 635 (721), 623 (713) |
| at most 10 creatures | 0 | 0 | 2 | 34 | 655 (739) |
| at most 8 creatures | 13 | 13 | 32 | 55 | 676 (753) |

- The least costly step is the healing seed at 225k: 7 lost gathers for 8 s. Beyond it, x 1.15 on the spike line removes the most per second (20 for 26 s), with 90
  clean gathers refused and the 90th percentile 51 s later. Only a cap removes the lost gathers of 8 and more.
- A lost gather costs no time in the clock, which has no death, wipe or cooldown use: it is a lower bound. The replay is the
  data the constants were set on. Differences of one or two gathers are not evidence.

### Evidence files of other slices that this merge changes or outdates

| file | what |
|---|---|
| `../i1903fi/project.cpp`, `projlib.py` | call the merged `Simulate`; a target may be one already fighting |
| `../i1903fi/README.md` | a member's healing in the cooldown plan is 76k, not 89k |
| "Fixes on the combined tree", healing per member | replaced by the section above |

### Landing list

As in the eleventh round: `compile_dungeon_guide.tank_at.patch.txt` and `den-of-nalorakk.guide.diff`, together. Both pass `git apply --check` on the
root repository now; the result is still `guides/den-of-nalorakk.guide` (5965f445aadd), and `tools/dungeon-guide/tests` pass 146 of 146 with both
applied. No new live conf key. The characters migration `2026_12_21_08` was free and is applied by the updater.

### Checks

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903ea` at 51bcdd45371 (the last C++ and SQL commit) | builds, boots, `running revision ok` |
| `tests/run-offline-tests.sh /tmp/i1903ea-t14` in the builder | 738146 assertions in 502 cases pass |
| `tools/tests/{rotation-dsl-tree,dslcheck-pool,dslcheck-siblings,dslview-kits}.py`, `dslcheck.py --check-engine` | pass |
| `bot-state-teardown.py --ref slice/i1903ea` / `bot-event-log-schema.py --ref slice/i1903ea` | 0 findings / schema unchanged |
| `compile_dsl.py --verify-migrations` / `--check-spells` | all 54 rows / 13 no-owner findings, as before |
| `compile_boss_events.py --check` on `2026_11_14_02`; guide SQL | current; the guides and their SQL are the eleventh round's files, not compiled again |
| `er`, `ey`, `ev`, `dp`, `dr`, `dt`, `dv`, `dx`, `eb`, `ee`, `ej`, `el`, `i1918b`, `fc`, `fe` checks, `sixth-round`, `ninth-round`, `tenth-round` | 5/5, 4/4, 3/3, 9/9, 10/10, 6/6, 10/10, 19/19, 8/8, 4/4, 7/7, 12/12, 5/5, 4/4, 7/7, 9/9, 6/6, 5/5 |
| `twelfth-round.check` (fd's rows, fi's column and migration; neither branch has a check file) | 7/7 |
| `Missing name`, failed `Validate()` lines, `wow-sql-migration check` | 0, 53, ok with 0 pending |
| `bots navlinks reload` | the links and the 2 gates (241812, 257361) |
| `DBErrors.log` against the eleventh round's last boot | `couldn't load path` lines aside, one `character_battleground_data` line with another guid |
| `den-key24.stage` | 66 lines, 66 ok, 0 failed; bots deleted afterwards |

Every number of this round is a projection or a replay. No party has fought with the merged projection.

## Twelfth round's numbers

For the one combined party run, with `docs/evidence/i1903ea/den-key20.stage` and both landing files compiled in. The earlier rounds' tables
stand except where a row here names the same metric.

| from | metric | command or source | before | expected |
|---|---|---|---|---|
| fd | Soothe and Shiv casts a party | the query of `../i1903fd/README.md` | 0 | above 0 (logged parties: 1-9 and 1-8) |
| fd | Matriarch swings with an enrage; health at Fortifying Brew | same | 58-64%; median 98% | toward the logged 9-14%; at most 50% outside a gather unless one ability is deadly |
| fd | tank deaths | `../i1903fd/run.sh deaths.py` | 88 in 108 tanks | lower |
| fi | creatures per gather at route pulls 1-12 | `Group.pull.capacity` rows, `result` `decide` | projected with the old rules: 1-10 | projected: 7, 11, 17 |
| fi | `party_heal_limit` | `learn` rows | - | near 245k; under 200k the seed is too high |
| fi | lost gathers of 8 and more | `outcome` rows | - | at most 1 in 4 |
| merged | route pull 12 dead; The Hoardmonger pulled | `../i1903ex/after12.py DB RUN` | 712; 1105 | 340-446; 551-709 (replaces ff's row; a lower bound) |
| merged | `decide` rows with `beside` above 0: a member's death within 30 s | the same rows against the death rows | - | not more per pull than without |
| merged | `cooldown_plan` row for driver 1297792 as the first window | `Group.controller.cooldown_plan` | - | `plan`, never `fresh` |

Read together: the 17-creature gather is outside the record (two gathers of 12 and more without a Spirit, both clean), fd's dispels and Fortifying Brew are what the tank has for them, and the
clock leaves no room for a wipe.

## Thirteenth round

Offline: no party, no wave. Merged after those, in this order, one merge commit each:

| branch | source head | what it holds |
|---|---|---|
| `slice/i1903fg` | 87b73566d9d | stacking and charged buffs spend one stack a cast; world migration `2026_12_21_21` |
| `slice/i1903fh` | 022d1e29f85 | Sentinel of Winter and Nalorakk hold still while they channel, Glacial Torment never on the current target, Cloak of Shadows, the tank blocks Echoes |
| `slice/i1903fk` | 1857f1c5c2b | carried creatures as `UnitKind::Carried`, `BotCarryRules::TankHolds` |
| `slice/i1903fl` | 225aa29d026 | `WholePulls`, `WindMeets`, the overlap in the calm, measured spikes |

### Conflicts and choices

| point | settled |
|---|---|
| rotation SQL (fh, fk), guide SQL `2026_12_21_04` (fk) | regenerated at the end |
| `260_outlaw.dsl` (fd, fh) | fh's Cloak of Shadows row on Glacial Torment ahead of the Crimson Vial row, with `not defensive_held` added (below) |
| `SpellMgr.cpp` target limits (fh) | both fixes |
| `BotCooldownSequence.cpp`, `BotHazardEscape.cpp` | both sides' test cases |
| `BotGatherCapacity.{h,cpp}` (fk) | merged without conflict: `TankIncoming` calls the present `LookupIncoming` |
| `BotPrepOrders.cpp` (fl) | merged without conflict: `NextBeside` asks `WindMeets` before `FitsBeside`, the overlap asks `PartySeeks` and `BotCrossOrders::IsCrossing`, `NoteResume` drops the overlap state |
| `BotCarryOrders.cpp` `Opens` | `TankHolds`, then `FitsBeside` with an empty fight |
| fl's characters migration | `2026_12_21_09_characters_bot_gather_incoming_spike_winter.sql` (`_08` is fi's `spike_from`, which runs first) |
| `264_restoration.dsl` | Riptide rows held while Unleash Life is up (below) |

### Cloak of Shadows and a held window

`_kits/defend_deadly.dsl 31224` casts on the rogue's own deadly projection unless `defensive_held`; it stands above the Torment row, so a
deadly Torment takes Cloak there. fh's Torment row did not ask `defensive_held` and would spend the 120 s cooldown seconds ahead of a planned
use; it asks it now. So (`BotDefensivePlan::HeldForWindow`): Cloak is kept from Torment while a raid damage window inside Cloak's cooldown is
projected to take the rogue below the floor; a window due within the plan's lead takes Cloak unless another defensive answers it; with no such
window Cloak goes to Torment at once. A held rogue keeps its Torment for Purify Spirit. fh's replay gave the rogue Cloak on every second
Torment without this hold.

### Unleash Life

The next Riptide, Chain Heal or Healing Wave spends it, and Riptide stands above both in the file (in i1903fg's replay of our casts Riptide
was the first spender of 152 windows of 285). The five Riptide rows outside an emergency (the two ahead of a party-wide hit, the absorb
lead row, the two on cooldown) now wait while Unleash Life 73685 is up, the healer stands and a member is at 90 percent or less, so the Chain
Heal or Healing Wave rows below take it. The emergency Riptide rows (moving, the healer itself hurt) and the gather's tank Riptide are as
before. A member at 86 to 90 percent with no projected loss can leave Unleash Life unspent until the next hit (10 s aura).

### A dealer's target, in order of precedence

One rule decides at each moment (`BotAI::UpdatePartyAssist`, `UpdateChainGatherAssist`):

| order | rule | when it holds |
|---|---|---|
| 1 | the controller's accepted target order, its unit in reach: an encounter's priority add, then the boss, then the carried creatures (`carry_kill` order, a kicker on a far carried caster); on trash the kill-first creatures, summoners and guard casters | a planner order exists; rules 2 to 4 are off (`ordered`) |
| 2 | chained pull: stack first, then a creature whose spike takes a whole pool, then most health (`ChainFocusPick`, eu and fi) | `ChainPullFocus`, no order |
| 3 | keystone trash pack on the tank: lethal first, then most health (`PackFocusPick`) | not a chained pull, no order, no encounter in progress |
| 4 | the assist's own pick (marks, the tank's target) | otherwise |

`LeftoverRuns` stops the health switch of rule 2 and all of rule 3. A carried pack fought before its boss is pulled has no order, so rules 2 and 3
apply to it, under `BotCarryOrders::HoldsDamage` in the gather.

### fl's spikes against a whole pool

`TakesWholePool` is true when a living member other than the tank has no more maximum health than the entry's `other_spike`. Read on the staged
+24 bots (`bots stats`, out of combat): Feral 908k, Outlaw 953k, Arms 997k, Restoration 1041k (Brewmaster 1329k, not counted).

| entry | creature | spike at +24 | takes a whole pool |
|---|---|---|---|
| 245146 | Grizzled Warbringer | 1012k | **yes** (Feral, Outlaw, Arms): the dealers now strike it first |
| 250478 | The Winter Squall | 808k | no |
| 241869 | Avatar of Determination | 745k | no |
| 241876 | Glacial Revenant | 635k | no |
| 241911 | Terra Rumbler | 530k | no |
| 245139 | Stormbound Mystic | 242k | no |
| 241874 | Frostfang | 65k | no |

All seven have `spike_from_s` 0. The Warbringer joins the Spirit of Hunger (1337k) and the Keen-Eyed Striker (996k: Feral and Outlaw). The server learns over the
seeds, so the answer can change in a run; a Stamina buff that lifts a pool over 1012k turns it off.

### Guide

`den-of-nalorakk.guide.diff` is i1903fk's diff (with i1903fe's) plus `../i1903fl/den-of-nalorakk.over-i1903fe.guide.diff`: route pull 22 left out, the new
`carry_kill` text. i1903ff's spawns 11000553, 11000558 and 11000566 are not in route pull 13. The result is `guides/den-of-nalorakk.guide`
(sha256 76f9b7220ef6). i1903fk's and i1903fl's `*.diff` files are ignored by the tree's `.gitignore` and are not committed on their branches; they were read
from the two slice worktrees. Both guide SQL files are compiled with the patched compiler and the world DB, DB2 and navmesh checks (18 legs followable in Den).

### Evidence files of other slices that this merge changes or outdates

| file | what |
|---|---|
| `../i1903dt/boot.check` line 2 | 11 rows with a spike at +24, not 4 (fl's seven) |
| `../i1903fh/boot.check` line 4 | the Cloak row reads `has_aura(1235549) and not defensive_held` |
| `../i1903fl/README.md` | its migration is `2026_12_21_09`; its simulation was run without fi's projection, fd and eu |

### Landing list

| file | for |
|---|---|
| `docs/evidence/i1903ea/compile_dungeon_guide.tank_at.patch.txt` | root `tools/dungeon-guide/`: the `tank_at` grammar, README and tests; the Den route test now expects 27 route pulls and 107 spawns |
| `docs/evidence/i1903ea/den-of-nalorakk.guide.diff` | root `dungeon_guides/den-of-nalorakk.guide` |

They land together: with only the patch the Den route test fails, with only the guide the compiler refuses `tank_at`. Both pass `git apply --check` on the
root repository; `tools/dungeon-guide/tests` pass 146 of 146 with both. No new live conf key. World `2026_12_21_21` and characters `2026_12_21_09` were free.

### Checks

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903ea` at 2c8225ff4a3 (the last C++ commit), then `--sql` for the guide SQL | builds, boots, `running revision ok` |
| `tests/run-offline-tests.sh /tmp/i1903ea-t15` in the builder | 738191 assertions in 507 cases pass |
| `tools/tests/{rotation-dsl-tree,dslcheck-pool,dslcheck-siblings,dslview-kits}.py`, `dslcheck.py --check-engine` | pass |
| `bot-state-teardown.py --ref slice/i1903ea` / `bot-event-log-schema.py --ref slice/i1903ea` | 0 findings / no failure |
| `compile_dsl.py --verify-migrations` / `--check-spells` | all 54 rows / 13 no-owner findings, as before |
| `compile_boss_events.py --check` on `2026_11_14_02` | current |
| `er`, `ey`, `ev`, `dp`, `dr`, `dv`, `dx`, `eb`, `ee`, `ej`, `el`, `i1918b`, `fc`, `fe` checks, `sixth-round`, `ninth-round`, `tenth-round`, `twelfth-round` | 5/5, 4/4, 3/3, 9/9, 10/10, 10/10, 19/19, 8/8, 4/4, 7/7, 12/12, 5/5, 4/4, 7/7, 9/9, 6/6, 5/5, 7/7 |
| `dt` boot check | 5/6, line 2 outdated (above) |
| fg's and fh's `boot.check` | 7/7; 3/4, line 4 outdated (above). fk and fl have no check file |
| `thirteenth-round.check` | 12/12 |
| `Missing name`, failed `Validate()` lines, `wow-sql-migration check` | 0, 53, ok with 0 pending |
| `bots navlinks reload` | the links and the 2 gates (241812, 257361) |
| `DBErrors.log` against the twelfth round's last boot, GUIDs and `load path` aside | no new line; fg's `spell_proc` warnings are gone |
| `den-key24.stage` | 66 lines, 66 ok, 0 failed; the five bots deleted afterwards |

No party has fought with this tree.

## Thirteenth round's numbers

For the one combined party run, with `docs/evidence/i1903ea/den-key20.stage` and both landing files compiled in. The earlier rounds' tables stand except
where a row here names the same metric. Each README names its archive arguments; the commands run in that slice's evidence directory.

| from | metric | command or source | before | expected |
|---|---|---|---|---|
| run | **key level** | i1903fq's projection by level (top of this plan) | +24 staged | +20 |
| fg | Sudden Ambush free / paid finishers | `../i1903fg/amb.py DB` | 0; 0.28 and 0.65 | `free 22568 1244483` near 0.30; `paid 285381` near 0.30 for 1244483 and 391876 |
| fg, this round | Unleash Life's first spender | `../i1903fg/effect.py DB RUNS` | 152 Riptide, 133 Chain Heal or Healing Wave | Chain Heal or Healing Wave in most windows (replaces fg's row) |
| fg | damage of a Shred or Swipe at 2 Clearcasting stacks against 1 | `../i1903fg/cc2.py DB` | 0.989 | about 1.0 |
| fh | Nalorakk swings | `../i1903fh/ours_swings.py DB` | 7.7-10 a minute | 3 to 5, none in 55-65, 120-136, 185-201 s |
| fh | Glacial Torment targets; the rogue's Torment | `observe <slice> logs --grep "Glacial Torment .* selected" --match tail`, the hit lines | tank possible | 3 a cast, never the tank; one tick on the rogue when Cloak is ready and not held |
| fh | Echoes blocked by the tank | `observe <slice> logs --grep "Echoing Fury [0-9]+ on"` | 0 | about half of 6, 12, 12 |
| fh | kill time and deaths, Sentinel of Winter and Nalorakk | `telemetry <slice> encounter <id> --ref` | - | up to 278 s, one pull |
| fk | tank alive at 100 s of The Hoardmonger with 13+14 carried; its landed damage | `../i1903fk/ours.py ARCHIVE:RUN`, `tankbalance.py 60 REF.json ARCHIVE:RUN` | dead in 6 of 11 | alive; near 0.8M a second, not above 1.0M |
| fk | the healer's rate on the tank below half health | `../i1903fk/healrate.py 60 REF.json ARCHIVE:RUN` | 126-153k | at 200k and more, take the three spawns again |
| fk | boss share of the dealers' damage 10-40 s; pack dead; pack within 8 yd at 5 s | `../i1903fk/damage100.py REF.json ARCHIVE:RUN`, `carry` rows | - | 25-45%; near 94 s; yes |
| fk | the Matriarch's swings; Mother's Wrath | same | 1.5-2.2M | near 0.9M; gone about 3 s after a Yearling's death |
| fl | seconds of valley and Winter, Heart of Rage | `../i1903fl/after_clock.py ours DB RUN --level 24` | - | 512-707; 271-362 of route pulls |
| fl | waits to the Sentinel, to Nanea | `../i1903fl/waits.py REF -- DB:RUN:24` | 67; 105 | 25-30; 15-20 |
| fl | `leftover` `overlap` rows on route pulls 19-21 | the query of `../i1903fl/README.md` | 0 | at least two a party |
| fl | The Winter Squall alone | `../i1903fl/low_after.py` | alone | not alone for more than 20 s |
| fl | learned spike of 250478, 241911, 245146 | `capacity` rows, `result` `incoming` | seeds | 0.8M, 0.5M, 1.0M |
| fl | damage on one creature and the exponent | `capacity` rows, `result` `learn`, field `curve` | - | 0.83M, 0.61 |
| fl | forces at Nalorakk's death | `observe <slice> logs --grep 'Mythic\+'` | - | 729 or more |

`REF.json` is written by `../i1903fk/refwindow.py`. fl's projection of the whole key is 2508 s (2347-2710) against a limit of 1921 s, with no draw in time.

## Fourteenth round

Offline: no party, no wave. Merged after those, in this order, one merge commit each:

| branch | source head | what it holds |
|---|---|---|
| `slice/i1903fm` | 46e33e1dc0b | one rule for a member's damage reductions in every estimate of a hit (`BotTakenDamage`, `BotTakenCurve`) |
| `slice/i1918e` | d728f3b847f | recovery after deaths and wipes: rules in `BotRecoveryRules`, checkpoint release, battle resurrection for every role in a keystone fight |
| `slice/i1903fj` | 9d1274804d3 | raid cooldowns planned over the whole fight, the tank on the mushrooms, instant heals first on an endangered member |
| `slice/i1903fo` | 2cdde41cd4c | dispel order by the health an aura leaves, defensives on periodic damage nobody removes |

### Conflicts and choices

| point | settled |
|---|---|
| rotation SQL (fm, fj, fo) | one side at each merge, regenerated once at the end |
| `BotCooldownPlanner.{h,cpp}` `ProjectWindows` (fj) | both: healing counts while the hits land (`DamageMs`), and an `Expected` window is never `Fresh` |
| `264_restoration.dsl` (fj) | merged without conflict: Stormstream Totem, Riptide, Unleash Life for an endangered member ahead of Chain Heal and Healing Wave, each once; fj removes the two rows that cast Riptide and Unleash Life while walking; the five Riptide rows that wait for Unleash Life are unchanged |
| `103_feral.dsl` (fo) | fo's Cat Form Frenzied Regeneration row follows the Bear Form form's Frenzied Regeneration row and stands ahead of fd's Soothe include: a druid at half health first |
| `260_outlaw.dsl` (fo) | one Cloak of Shadows row ahead of Crimson Vial: `aura_loss_pct(1) >= 60 and not defensive_held` |
| `tests/game/BotDispelOrders.cpp`, `BotCooldownSequence.cpp` | both sides' test cases |

### Edits

- **A wipe forgets the carry lane's too-heavy bosses**: `BotCarryOrders::NoteResume` clears `CarryState::TooHeavy` (fk's one
  latch), so the retry names it again. `BotDungeonMgr::IsWipeRecovery` and `::EncounterInProgress` have no caller left.
- **The known aura loss takes the standing reductions once.** fm keeps a periodic tick's amount before the passing damage taken
  auras; fo's `BotAuraLoss::Ticks` read it as the tick that lands. It now carries the tick's `BotTakenCurve` and multiplies each
  landing tick by the share standing then (`aura_loss_pct`, `aura_lowest_pct`, the hold on a last defensive, the dispel order).
  One case in `tests/game/BotAuraLoss.cpp`.
- **A held Cloak of Shadows is not waited for**: `Application::SelfCure` is false while `DefensiveHeldForWindow` holds Cloak for a
  loss of `SelfCureLossPct` or more, so the healer is ordered at once. The read has no offline test.
- fm's rule against the other branches' fillers: `BotTimeline::Target` is filled only in `BotRotationMgrTimelineBuild.cpp` and
  `ExternalClaim` only through `ProtectionOf`; both set fm's fields. The gather projection, the winter spike and the overlap fill
  neither.

### Added source lines of the branches that are not in this tree

Each branch's own lines, without `docs/` and generated rotation SQL: fm and i1918e none; fj one (`DefensiveHeldForWindow`'s
health line, replaced by fo's); fo nine (the edits above).

### Open

- `../i1903fo/carry-22.guide.diff` (`into 244100 keys 19-23` for route pull 22) is not added: `../i1903fq/README.md` shows that carrying it would only replace route pulls 23 and 25, and at +20 costs 18 s.
- Fortifying Brew lowers no damage on this server: nothing casts its aura 120954 (`../i1903fm/README.md`). Fixed in the sixteenth round (`slice/i1903fr`).
- The dispel plan's `SelfCure` applies to every rogue bot that knows Cloak of Shadows; only the Outlaw rotation has the
  `aura_loss_pct` row. An Assassination or Subtlety rogue keeps its Torment waiting for `SelfCureMs`.

### Guide and landing list

No branch changes the guide. Both guide SQL files compiled again with the patched compiler, the world DB, DB2 and navmesh checks:
no difference outside comments. The landing list is the thirteenth round's: `compile_dungeon_guide.tank_at.patch.txt` and
`den-of-nalorakk.guide.diff`, together; both pass `git apply --check` on the root repository. No new live conf key, no new
migration.

### Evidence files of other slices that this merge changes or outdates

| file | what |
|---|---|
| `../i1903dt/boot.check` line 2 | updated: 11 rows with a spike at +24 |
| `../i1903fh/boot.check` line 4, `../i1903fo/boot.check` line 3, `thirteenth-round.check` line 4 | updated: the Cloak of Shadows row |
| `../i1903fm/README.md` "Merge notes" | done: the callers of its new signatures compile and fo's aura loss takes the curve |

### Checks

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903ea --force` | builds, boots, `running revision ok` |
| `tests/run-offline-tests.sh /tmp/i1903ea-t16` in the builder (new directory) | 738342 assertions in 532 cases pass |
| `tools/tests/{rotation-dsl-tree,dslcheck-pool,dslcheck-siblings,dslview-kits}.py`, `dslcheck.py --check-engine` | pass |
| `bot-state-teardown.py --ref slice/i1903ea` / `bot-event-log-schema.py --ref slice/i1903ea` | 0 findings / no failure |
| `compile_dsl.py --verify-migrations` / `--check-spells` | all 54 rows / 13 no-owner findings, as before |
| `compile_boss_events.py --check` on `2026_11_14_02` | current |
| `er`, `ey`, `ev`, `dp`, `dr`, `dt`, `dv`, `dx`, `eb`, `ee`, `ej`, `el`, `i1918b`, `fc`, `fe`, `fg`, `fh`, `fj`, `fo` checks | 5/5, 4/4, 3/3, 9/9, 10/10, 6/6, 10/10, 19/19, 8/8, 4/4, 7/7, 12/12, 5/5, 4/4, 7/7, 7/7, 4/4, 4/4, 6/6 |
| `sixth-round`, `ninth-round`, `tenth-round`, `twelfth-round`, `thirteenth-round`, `fourteenth-round` | 9/9, 6/6, 5/5, 7/7, 12/12, 7/7 |
| `wow-sql-migration check --stack i1903ea`, `Missing name` | ok with 0 pending, 0 |
| `DBErrors.log` against the thirteenth round's last boot, GUIDs and `load path` aside | no new line |
| `den-key24.stage` | 66 lines, 66 ok, 0 failed; the five bots deleted afterwards |

No party has fought with this tree.

## Fourteenth round's numbers

For the one combined party run, with `den-key20.stage` and both landing files compiled in. The earlier rounds' tables stand except
where a row here names the same metric. Each README names its readers; the commands run in that slice's evidence directory.

| from | metric | command or source | before | expected |
|---|---|---|---|---|
| fm | second protections judged deadly by the old rule only (Outlaw) | `../i1903fm/readers/extract.py NEW DB`, `rule.py NEW` | 72 (dj) | near 0 |
| fm | estimate over the landed hit while a reduction stands | the same | 1.18-1.64 | 0.92-1.09 |
| fm | `learn_cast` events with `unreduced` above `total` | run's telemetry | no field | under a defensive only |
| fm | deaths by a hit with a defensive ready | run's telemetry | - | not higher |
| fm | Fortifying Brew ratio | `../i1903fm/readers/brew.py NEW` | 1.00 | 1.00 until 120954 is applied |
| i1918e | `Group.recovery.relocated` with `why=hop` at the Ethereal Pyre | `../i1918e/recoveries.py` | 131 in 32 of 89 wipes | none |
| i1918e | `wipe_hold_end` `since_wipe_s` | same | 90 in 51 of 78 | below 90 unless a creature walks home |
| i1918e | a damage dealer dead in keystone trash with a charge ready | `Group.recovery.call` | waits 68-96 s | `wait_battle_res`, then `resurrected_by_player` |
| i1918e | `Combat.death.revived` after The Hoardmonger's death | `at_x`, `at_y` | (4411, -4920) | near (4252, -5284) |
| i1918e | first death to next pull, median, wipe / no wipe | `../i1918e/README.md` | 214.2 / 100.7 s | about 155 / 94 s |
| fj | tank's share of Toxic Spores; its health at four stacks | `../i1903fc/ours_soaks.py DB:RUN`, 1234846 hit rows | 1 of 96 | about half; 40% or more |
| fj | instant heals a minute while a member misses 45% (Riptide / Unleash Life / Stormstream) | `../i1903fj/ours_healing.py DB:RUN ours.pkl`, `healer_casts.py` | 3.8 / 0.7 / 0.9 | about 10 / 5 / 5 |
| fj | healing on a member missing 45 / 60% | `../i1903fj/heal_model.py ours.pkl` | 153 / 213k/s | 200 / 270k/s |
| fj | bellows with a raid cooldown | `cooldown_plan` rows | 2, 2, 3, 5 | one each on four of six, the last included |
| fo | creatures at the Sentinel's pull | `telemetry <slice> encounter <id>` | - | no Rumbling Ward 1296519 |
| fo | first dispel of each Glacial Torment; ticks a member takes | `Combat.dispel` rows of 1235549 | oldest first | the lowest member; 1, 5 and 9 ticks, 1 on the Outlaw when Cloak is ready and not held |
| fo | defensive on the 9-tick member | casts of 118038, 22812, 108271, 386208 | - | within 2 s |
| fo | Frenzied Regeneration with Cat Form standing | casts of 22842 | - | 2 or more in the fight under half health |

fj's Toxic Spores and healing figures and fo's Torment replay were computed without fm's rule and without each other.

## Fifteenth round

Offline: no party, no wave. Merged after those, in this order, one merge commit each:

| branch | source head | what it holds |
|---|---|---|
| `slice/i1903fn` | fa6274a3b08 | a kick order whose member cannot kick goes to one that can, stops when no kick is in time, `interrupts_short` |
| `slice/i1903fq` | 4debaab7fd2 | a finished carry frees the overlap, a boss brought to a fight the tank holds, Nanea's intro while the last pack dies, the walk pace lane (`BotPaceOrders`, `bot_walk_pace`), the carry from afar |

### Conflicts and choices

| point | settled |
|---|---|
| rotation SQL (both merges) | one side at each merge, regenerated once at the end |
| `2026_12_21_09_characters_bot_walk_pace.sql` | renamed `2026_12_21_10_...` (`wow-sql-migration next`); fl's winter spike migration is in the tree once, as `..._09_...` |
| guide | fq's `den-of-nalorakk.guide.diff.txt` applied to the root file gives this tree's `guides/den-of-nalorakk.guide` byte for byte: nothing taken |
| guide and encounter guide SQL | compiled again with the patched compiler and the slice's world DB: no difference |
| `bot_boss_event_cast` SQL | `compile_boss_events.py --check` current |
| `BotGatherCapacity::TankIncoming` | fq's `others` argument on the rows with the later rounds' spike columns: it returns the steady rate, which is what `HitsTankOnly` and `TankHolds` weigh |
| `BotRecoveryOrders` against the pace lane | every recovery order (dead, run-back, regroup) is given while `Run::Recovery.Active` is set and closed when it is reset, and the lane leaves such a run alone |
| `BotCarryOrders::NoteResume` against fq's `Carry.Boss` / `Carried` for a boss brought to a fight | it clears both, and `ReadyHeldMs`: no edit |

### Edits

- **A wipe forgets the boss brought to a fight**: `BotPrepOrders::NoteResume` clears `run.Pull.OverlapBoss` (the pre-pull is skipped for that boss),
  `OverlapPickMs` and the party's `OverlapTooHeavy`, so the retry names a too-heavy boss again as the carry lane does. `LeftoverMaxMs` is set with every new leftover and
  read only while one lives.
- `BotPaceOrders.cpp` reads `Rows` through a const reference with `find`; `operator[]` could insert from a map thread.
- The kick lane's learned cast cost (`KickNeedCost`, fn) takes the member's passing reductions at the cast's end: fm's `EstimateHitDamage` needs that time. The
  time is the running cast's remaining time, else the spell's cast time.

### Added source lines of the branches that are not in this tree

fn: one (the `EstimateHitDamage` call). fq: the `Rows.count` / `Rows[...]` lines of `BotPaceOrders::Plan`.

### Open

- The pace lane leaves out a tank on a nav-link crossing, not another member on one.
- Four Tenders begin more Earth Bolts than five members interrupt (`../i1903fn/README.md`); `BotGatherCapacity` does not count it.
- Not seen on a server: the overlap after the carry, Nanea's intro with the pack alive, any pace cast, the carry from afar, the hand-over of a kick.

### Guide and landing list

Unchanged: `compile_dungeon_guide.tank_at.patch.txt` and `den-of-nalorakk.guide.diff`, together; both pass `git apply --check` on the root repository. No new live conf
key. One new characters migration (`2026_12_21_10_characters_bot_walk_pace.sql`).

### Checks

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903ea` on the merged tree | builds, boots, `running revision ok` |
| `tests/run-offline-tests.sh /tmp/i1903ea-t17` in the builder (new directory) | 738433 assertions in 544 cases pass |
| `tools/tests/{rotation-dsl-tree,dslcheck-pool,dslcheck-siblings,dslview-kits}.py`, `dslcheck.py --check-engine` | pass |
| `bot-state-teardown.py --ref slice/i1903ea` / `bot-event-log-schema.py --ref slice/i1903ea` | 0 findings / no failure |
| `compile_dsl.py --verify-migrations` / `--check-spells` | all 54 rows / 13 no-owner findings, as before |
| `er`, `ey`, `ev`, `dp`, `dr`, `dt`, `dv`, `dx`, `eb`, `ee`, `ej`, `el`, `i1918b`, `fc`, `fe`, `fg`, `fh`, `fj`, `fo` checks | 5/5, 4/4, 3/3, 9/9, 10/10, 6/6, 10/10, 19/19, 8/8, 4/4, 7/7, 12/12, 5/5, 4/4, 7/7, 7/7, 4/4, 4/4, 6/6 |
| `sixth-round`, `ninth-round`, `tenth-round`, `twelfth-round`, `thirteenth-round`, `fourteenth-round`, `fifteenth-round` | 9/9, 6/6, 5/5, 7/7, 12/12, 7/7, 5/5 |
| `wow-sql-migration check --stack i1903ea`, `Missing name` | ok, 0 |
| `DBErrors.log` against the fourteenth round's last boot | no new line but creature GUID numbers |
| `den-key20.stage` | 66 lines, 66 ok, 0 failed; the five bots deleted afterwards |

No party has fought with this tree.

## Sixteenth round

Offline: no party, no wave. Merged after those, in this order, one merge commit each:

| branch | source head | what it holds |
|---|---|---|
| `slice/i1903fp` | 41d2712c68e | the first 10 s of a stand: openers on the stacked pack, majors wait for a stand |
| `slice/i1903ft` | 7ee2e1d1aca | a member's own defensives planned over the whole fight (The Hoardmonger's throws) |
| `slice/i1903fr` | abe245061b4 | defensive spells that did nothing or a wrong amount (Fortifying Brew, Rallying Cry, barriers, Sentinel) |
| `slice/i1903fv` | 51c695b9cc2 | the gather projection walks its creatures' interruptible casts |
| `slice/i1903fu` | 7a29ca8abb3 | a stand clear of patrol walks; the Berry Bush asks the projection |
| `slice/i1903fw` | 0563041e502 | enrage dispels, Cloak of Shadows, periodic-damage defensives |

### Conflicts and choices

| point | settled |
|---|---|
| rotation SQL | one side at each merge, regenerated once at the end |
| `71_arms.dsl` Battle Stance row (fp) | fp's `pack_stacked(8, 60)` with this tree's `aura_loss_pct(0) < 30` |
| `BotRotationMgrInternal.h` gates (fp) | both `G_InterruptsShort` and `G_BurstWaitsForStand` |
| `2026_12_21_04` guide SQL header (fp) | this tree's; no branch of this round changes a guide |
| `103_feral.dsl` Frenzied Regeneration (ft) | ft's 40 percent for the Bear Form row; this tree's Cat Form row with Empowered Shapeshifting stays |
| `264_restoration.dsl` Astral Shift (ft) | both `aura_lowest_pct <= 25` and `not defensive_held` |
| `DefensiveHeldForWindow` (ft) | `auraPct` stays in the danger test and in the lowest health the whole-fight hold reads |
| `269`, `270` (fw) | the deadly row asks the aura 120954; the periodic row is the new kit `_kits/defend_periodic_aura.dsl 115203 120954`; `[BotDefensiveAura]` refuses `defend_periodic.dsl 115203` |
| `BotGatherCapacity.{h,cpp}` (fu) | `FitsCalled` builds its fighting targets with fv's `MakeTarget` and the first cast times of `ProjectBeside`; the called creature has `MaxHealth`; `TankIncoming` keeps the `others` argument |
| world `2026_12_21_21_world_defensive_cooldowns.sql` | `..._22_...` |
| characters `2026_12_21_10_characters_bot_gather_incoming_casts.sql` | `..._11_...`; `../i1903fv/boot.check` names it |
| characters `2026_12_21_10_characters_bot_dungeon_gate_calls.sql` | `..._12_...` |

### Edits

- **A wipe clears the carry's pull time** (`BotCarryOrders::NoteResume`, `Run::Carry.PulledMs`).
- **`InterruptibleCasts`** asks `EstimateHitDamage` for a time past every aura's end: of a member's passing reductions only those
  without an end (a stance, an area's aura) count. The passive ones are in the unreduced amount and leave the share, so each counts
  once. No offline test (it reads units).
- **The fight's place of a brought pack** (`FitsBeside`): `BotPatrolOrders::Joiners` tests one place, without a stand the last creature
  of the pack handed in. `FitsBeside` now hands in the place of the creatures already fought, so fq's boss brought to a fight and the
  overlap test the fight and not where the next pack waits. The carry from afar hands in the boss (`BotCarryOrders` `Opens`), where
  the pack is brought. The gather's own decision is unchanged: its stand, else the end of the pulls taken.
- **The called creature has no casts in the projection**: `RepeatedCastsOf` and the damage estimate take a creature on the map.
  The one creature a use calls, Keen-Eyed Striker 245752, repeats no cast with a cast time (Razor Dive 1238440 is instant), so
  nothing is left out today.

### fw's periodic-damage rows against ft's plan

`not defensive_held` covers every spell the rows name. The gate adds the asked spell to the member's defensives, and each of the 23
specs with a `defend_periodic` row has a `self_deadly` row of the same spell, so the whole-fight plan and the planned orders hold that
spell too. Tank specs have no such row. As ft's rule says, a kept defensive is released at 25 percent health or less, or at half or
less with a projected health of 25 percent or less; an aura's loss alone does not release it above half health.

### Checks of earlier rounds that this merge changes

| file | what |
|---|---|
| `../i1903ev`, `fc`, `fh`, `fj`, `fo` `boot.check`, `thirteenth-round.check`, `fourteenth-round.check` | failed `Validate()` lines 53 -> 52: Prismatic Barrier's script loads (fr) |
| `../i1903dt/boot.check`, `thirteenth-round.check` | 11 -> 12 rows with a spike at +24: fu's migration copies 241816's rows to 245752 |
| `../i1903fh/boot.check`, `../i1903fo/boot.check` | the Cloak of Shadows row is asked of spec 260: fw gives 259 and 261 the same row |

### Checks

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903ea --force` | builds, boots, `running revision ok` (1f42f23b4155; the later commits are evidence and checks) |
| `tests/run-offline-tests.sh /tmp/i1903ea-t18` in the builder (new directory) | 747682 assertions in 561 cases pass |
| `tools/tests/{rotation-dsl-tree,dslcheck-pool,dslcheck-siblings,dslview-kits}.py`, `dslcheck.py --check-engine` | pass |
| `bot-state-teardown.py --ref slice/i1903ea` / `bot-event-log-schema.py --ref slice/i1903ea` | 0 findings / no failure |
| `compile_dsl.py --verify-migrations` / `--check-spells` | all 54 rows / 13 no-owner findings, as before |
| `compile_boss_events.py --check`; both guide SQL files compiled from `guides/` with the patched compiler | current; no difference outside comments |
| `er`, `ey`, `ev`, `dp`, `dr`, `dt`, `dv`, `dx`, `eb`, `ee`, `ej`, `el`, `i1918b`, `fc`, `fe`, `fg`, `fh`, `fj`, `fo`, `fv` checks | 5/5, 4/4, 3/3, 9/9, 10/10, 6/6, 10/10, 19/19, 8/8, 4/4, 7/7, 12/12, 5/5, 4/4, 7/7, 7/7, 4/4, 4/4, 6/6, 7/7 |
| `sixth-round`, `ninth-round`, `tenth-round`, `twelfth-round`, `thirteenth-round`, `fourteenth-round`, `fifteenth-round`, `sixteenth-round` | 9/9, 6/6, 5/5, 7/7, 12/12, 7/7, 5/5, 13/13 |
| `wow-sql-migration check --stack i1903ea`, `Missing name` | ok with 0 pending, 0 |
| `DBErrors.log` against the fifteenth round's boots | no new line form; the `couldn't load path` count varies from boot to boot (0 to 17) |

No stage file was loaded and no party has fought with this tree.

### Guide and landing list

Unchanged: `compile_dungeon_guide.tank_at.patch.txt` and `den-of-nalorakk.guide.diff`, together; both pass `git apply --check` on the
root repository. No new live conf key. New migrations: world `2026_12_21_22`, characters `2026_12_21_11` and `_12`.

### Numbers for the one party run (+20, `den-key20.stage`)

The expected values are each branch's own estimate, mostly at +24 and made without the others. A time or a death count at +20 is
expected lower; `DB` and `RUN` as above, `NEW` the run's unpacked telemetry database. Each script is in the branch's evidence
directory.

| from | metric | command or source | before | expected |
|---|---|---|---|---|
| fp | first Avatar / Incarnation after a stand; first Adrenaline Rush | `../i1903fp/latency.py` | 8.3 s; 0.6 s | 4-5 s; 3-5 s |
| fp | Blade Flurry, Roll the Bones, Sweeping Strikes | `../i1903fp/opening.py` | | cast within 2 s of the stand |
| fp | dealers' distance to the boss at a carried pull | `../i1903fp/carry_ref.py` | 50 yd | under 35 yd |
| fp | majors held for a larger stand | `burst_schedule` events | | some, each followed by a cast at that stand |
| fp | Arms threat holds, 0-10 s after a stand | `threat_hold` events with `hold_ceiling` | 0.9 s | under 1.5 s (Arms is held more often) |
| ft | defensives at the throws | `defensive_order` rows with `spell`, `land_in_ms` | none | Barkskin about 1.5 s before every other channel, Survival Instincts and Die by the Sword at every third |
| ft | Barkskin at a Ravenous Bellow; Bear Form before it | the same rows against the bellow times | bellows 1, 3, 5 | none; Bear Form 0 to 1.4 s before each |
| ft | first of the four to die, defensives ready | `../i1903ft/deaths.py DB:RUN` | Barkskin on cooldown in 10 of 10 | used in the last 10 s or due at the next channel |
| fr | hits under Fortifying Brew over those without; the aura 120954 on hits | `../i1903fm/readers/brew.py NEW`, `../i1903fr/readers/ratio.py NEW` | 1.00; absent | 0.80; present (replaces fm's row) |
| fr | maximum health under Rallying Cry | `max_hp` of `Combat.damage.taken` within 10 s of 97462 | x1.12 | x1.17 |
| fr | Fortifying Brew and Rallying Cry as `cast_unverified` | `rotation` events with spell 115203, 97462 | nearly all | nearly none |
| fr | health at Fortifying Brew outside a gather; tank deaths | i1903fd's `plan_ref.py`, `deaths.py NEW` | median 98%; 41 in 45 | 40% or less; lower |
| fv | route pulls 10-12, `chosen` in `decide` rows | `../i1903fv/README.md`, the queries | 17 | at +24 13, then 4; at +20 17, the pulls about 108 s (89) |
| fv | `casts_finished` of a gather against its finished casts; finished Earth Bolts a minute with two Tenders | the same; `../i1903fn/casts.py` | -; 2.5 | within a third; lower |
| fv | `casters_overrun` with `overrun` true | `controller` events | | only with three or more casters; Tenders die before Gatherers |
| fu | parties that engage patrol 11000565 | `pull.engaged` rows with `spawn_id` 11000565 | 13 of 18 | clearly under 7 |
| fu | stands moved, none found; waits for a patrol | `hold_spot` / `chain` rows with `beside_head`; `patrol_pass` `waited_ms` | - | `beside_head` at route pull 11, few `stand_patrol_none`; mean 2-3 s, longest under 20 |
| fu | the Berry Bush's answers | `gate.called` rows | - | mostly `fits` |
| fw | enrage dispels by spec; periodic-damage defensives | dispel and cast events of 2908, 5938, 19801, 115078, 372048 | - | a cast where a party member knows the spell; no defensive spent above half health that ft's plan keeps |

### Open

- The Feral's Cat Form Frenzied Regeneration row (at 50 percent) does not ask `defensive_held` and spends the one charge ft keeps for
  the throws. ft's replay of the same rule was within the seeds' spread (248 against 239 lost of 1000).
- Astral Shift on an aura's loss alone now waits for half health when the whole-fight plan keeps it.
- Stand moves of fu at route pulls 2-12 and 20-21, among them the guide's own `party` stand (4303,-5033) of chain 12, are seen only in
  a replay.
- Two members on one enrage are not coordinated (fw). Rewind, Sentinel's stack delay and the three unloaded talent scripts stay (fr).
- fp's threshold, ft's hold, fu's stand and fv's sizes have never run in a server fight together; `casts`, the carried pull's distance
  and the patrol stand move the same clock and their projections do not add up.


## Seventeenth round

Offline: no party, no wave. Merged after those, in this order, one merge commit each:

| branch | source head | what it holds |
|---|---|---|
| `slice/i1903fs` | 3d088692296 | Nature's Swiftness first for an endangered party member; `../i1903fs/tank-replay/sim.diff.txt` |
| `slice/i1903gb` | 2df0dca3973 | Celestial Infusion and a Purifying Brew charge kept for the next heavy boss cast (`tank_hit_ms`) |
| `slice/i1903ga` | 0a7f95b5549 | a crowd control held on the creature at a gate's spawn (`BotHoldOrders`); the Keen-Eyed Striker comes by itself |
| `slice/i1918f` | b9dd45f5431 | the puller as the controller's puller lane (`BotPullerOrders`), order kind `pull` |
| `slice/i1903fy` | a01dc917539 | Primal Wrath's Rip on every creature it strikes; Burn Incense before the stand |
| `slice/i1903fz` | 39b0d97ef27 | The Hoardmonger's Bonespikes and Rotten Mushrooms; soak walks round lasting areas; the tank clears circles |
| `slice/i1903gc` | b5878ae6873 | player spells that did not do what the client data says (Rewind, Vampiric Embrace, Fire Breath and others) |
| `slice/i1903gd`, partly | 0a1bcdf1eb1 | Lava Burst's critical strike chance raises its damage for every specialization; the Blood Fury 33697 row |

**Held back from `slice/i1903gd`**: the party damage block of `264_restoration.dsl`, the removal of the three older damage rows (Chain Lightning
at five or more, Flame Shock, Lava Burst) and the test case for that block. Those parts are as before the merge. `../i1903gd/` stays; line 2 of
`../i1903gd/rows.check` asks for the block and fails here by design.

Not merged: `slice/i1903fx` (its shorter route waits for an order that fetches a missing pack).

### Conflicts and choices

| point | settled |
|---|---|
| rotation SQL | one side at each merge, regenerated once at the end |
| `BotCooldownPlanner.h` (gb, fz) | the two sides differ only in the order of two sentences of one comment; this tree's order stays |
| `DefensiveHeldForWindow` comment (gb, fz) | the comment that names the aura nobody removes, which the merged condition asks |
| `BotOrderBoard`, `BotOrderEmit`, `BotInstanceController` (i1918f) | both new order kinds, `Hold` (ga) and `Pull` (i1918f), with both lanes' state and friend declarations |
| world `2026_12_21_22_world_den_of_nalorakk_berry_striker.sql` (ga) | `..._23_...` |
| characters `2026_12_21_11_characters_den_of_nalorakk_berry_striker.sql` (ga) | `..._13_...` |
| world `2026_12_21_23_world_player_spell_scripts_client_data.sql` (gc) | `..._24_...` |
| `2026_12_21_22_world_defensive_cooldowns.sql` (gb, gc) | the same file as this tree's: present once |

### Edits

- `BotGatherProjection::FightPlace` holds the place rule of `BotGatherCapacity::FitsBeside`, with a test case: nothing is asked without a next
  creature, so two empty lists give false. `FitsBeside` returned false there before this round too.
- **Learned gather rows**: the 29 rows of `bot_gather_incoming` with `source='learned'` that party run 1 left
  (`party-run-1/learned-rows-after.txt`) are deleted from the slice's characters database; the 27 rows of the reference log stay.

### Added source lines of the branches that are not in this tree

Of each branch's own commits: the two `OrderKind` lines of ga and i1918f (combined), lines of fz that its own later commit replaced
(`BotGroundWalk.cpp` is the branch head's), and the held-back parts of gd. Every new test case of the eight branches is here but gd's one.

### Checks of earlier rounds that this merge changes

| file | what |
|---|---|
| `thirteenth-round.check`, `fourteenth-round.check`, `../i1903ev`, `fc`, `fh`, `fj`, `fo` `boot.check`, `../i1903fs/rows.check`, `../i1903gd/rows.check` | failed `Validate()` lines 52 or 53 -> 47 (gc) |
| `sixteenth-round.check` line 5 | no bush calls a creature any more (ga): `seventeenth-round.check` asks for `guard_entry` |
| `../i1903dl/tidal.check`, `../i1903dw/nalorakk.check` | their failing lines count fight lines; no fight in this boot |

### Checks

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903ea` on the merged tree | builds, boots, `running revision ok` |
| `tests/run-offline-tests.sh /tmp/i1903ea-t19` in the builder (new directory) | 747882 assertions in 589 cases pass |
| `tools/tests/{rotation-dsl-tree,dslcheck-pool,dslcheck-siblings,dslview-kits}.py` with `SRC` this tree, `dslcheck.py --check-engine` | pass |
| `bot-state-teardown.py --ref slice/i1903ea` / `bot-event-log-schema.py --ref slice/i1903ea` | 0 findings / schema unchanged (v8) |
| `compile_dsl.py --verify-migrations` / `--check-spells` | all 54 rows / 13 no-owner findings, as before |
| `compile_boss_events.py --check` | current |
| `seventeenth-round.check` / `sixteenth-round.check` | 15 of 15 / 12 of 13 (line 5, above) |
| `did not pass Validate` / `Missing name` | 47, as gc's boot / 0 |
| `wow-sql-migration check --stack i1903ea` | ok, 0 pending |
| `DBErrors.log` against party run 1's boot | no new line form but creature GUIDs of `couldn't load path` |

No stage file was loaded and no party has fought with this tree. The guide and its landing list are unchanged by this round. No new live
conf key. New migrations: world `2026_12_21_23` and `_24`, characters `2026_12_21_13`; `2026_11_25_11_world_den_of_nalorakk_hoardmonger.sql`
is edited in place (fz).

### What a party run should show, by branch

The expected values are each branch's own estimate, made without the others. `DB` and `RUN` are the run's unpacked telemetry database
and run_id. Scripts and queries are in the branch's evidence directory.

| from | metric | command or source | before | expected |
|---|---|---|---|---|
| fs | endangered moments with Nature's Swiftness within 2.5 s; presses with a member endangered | `../i1903fs/party.py` | 15%; 20% | higher (60 s cooldown caps it) |
| fs | Healing Tide 114942 heals | the same | 0 | more than 0 |
| gb | Celestial Infusion 1241059 at Nalorakk | `../i1903gb/README.md`, the queries | - | one 0-5 s after each Forceful Slam 1297797 cast begins, or standing |
| gb | the Slam on the external lane; tank's lowest health | the same | no row | a row per Slam; about 50 / 40 / 28% at +20 / +22 / +24 |
| ga | hold orders by end; controls ended early | `../i1903ga/README.md` section 6 | never issued | mostly landed; 0 |
| ga | errands with a hold; bushes lost (`steals the offering`); parties fighting 245752 | the same | - | one a party; 0; 0 with a holder |
| i1918f | `Group.pull.pull` pickers and `gave_up` by reason | `../i1918f/README.md` | parent's archive | same pickers, `route` most; no more give-ups |
| i1918f | `Group.controller.order` `kind=pull`; `Group.pull.route_pull` | the same | - | one `accepted` per pull, each closed once; the route's order |
| fy | struck creatures with Rip; Rip's share of creature-seconds | `../i1903fy/ripshare.py`, `uptime.py Feral` | .74-.81; .75 | .97 and more; .88 and more |
| fy | Primal Wrath casts a minute at 8+ creatures | `split.py Feral` | 10.6 | 7-9 |
| fy | Between the Eyes, share of the stand; first Burn Incense | `uptime.py Outlaw`, `incense.py` | .62; 0.9 s after | .85 and more; 1-2 s before |
| fz | Bonespiked stays; yards inside areas on a soak walk | `../i1903fz/spikes_ours.py`, the query | tank 12 a minute | well under; far under the straight line's |
| fz | who soaks; Putrid Burst, Toxic Spores ticks | `../i1903fc/ours_soaks.py`, `ledger_ours.py` | tank at most 12 yd | tank about 40% of touches; no burst; tank ticks above each dealer's |
| gc | no party table in the branch; Rewind 363534 in a party with a Preservation Evoker | `party_taken_pct(5000) >= 260` | planned before a hit | cast after damage; none in the Den line-up without that specialization |
| gd | Lava Burst critical hit with Flame Shock | `../i1903gd` `amounts` | 122-125k | about 170k |
| gd | Blood Fury 33697 casts | cast events of 33697 | 0 | cast at stands and bosses |

gd's other expected numbers (damage casts a minute, healer damage at The Hoardmonger) belong to the held-back block.
