# i1903fo: what is carried into Sentinel of Winter 244100, and the members that carry Glacial Torment to its end (item 1903)

Offline: no party was staged, one bot was staged for one console check. Base: i1903ea a84d91ee504 with i1903fh 022d1e29f85. References: the +21 to +25 kills (+24 is
Rq8vjW6TXLaMwYPA#1), the windows of `../i1903fh/lib.py`.

## Result

- **Our guide carries nothing into this boss.** The Terra Rumbler 241911 whose Rumbling Ward costs `../i1903fh`'s replay its fights belongs to route pull 21, which
  our party kills. The rows of that replay without the ward are the ones that describe our plan: no death at healing x1.0 or x0.85.
- With the ward at +24 and healing x0.85 every fight still loses the Warrior after all changes, in the 60s, now from Frozen Tempest on top of the ward. Up to +23 none does.
- Four changes to the Torment itself (below). At x1.0 with the ward they take fights with a death from 9% to 0.
- The core allows Frenzied Regeneration in Cat Form. It has one charge, not the two i1903fh's replay gave it.

## What is carried, in the references (`ward.py`, `ward.txt`; pack: `../i1903fe/pack.txt`)

| | +21 | +22 | +23 | +24 | +25 |
|---|---|---|---|---|---|
| Frostfangs x3, last hit, s | 44-48 | 39-47 | 43-56 | 72-75 | 57-72 |
| Frigid Maulers x2 | 55, 77 | 65, 65 | 73, 74 | 94, 96 | 83, 92 |
| Terra Rumbler, health on arrival | 17% | 43% | 44% | 49% | 61% |
| Terra Rumbler, last hit | 14 | 74 | 95 | 106 | 128 |
| wards broken in the fight | 1 | 4 | 5 | 5 | 7 |
| each ward lasted, s | 5 | 6-16 | 7-19 | 10-18 | 5-21 |
| pulses, on all five | 10 | 27 | 38 | 40 | 47 |
| damage into the shield, M | 5.4 | 19.7 | 25.8 | 29.0 | 40.4 |

- Frostfangs and Maulers (route pull 22) hit only the tank. The Rumbler comes over from route pull 21 half dead.
- Rumbling Ward 1296518: absorbs a fifth of the Rumbler's maximum health, 60 s, pulses 1296519 every 2 s on everyone within 60 yd (193k unmitigated at +24), cast every
  18 to 21 s (one gap of 25.5 s). All 22 wards ended by being broken. No interrupt or dispel lands on it in any log; it is instant, has no dispel type in its data.
  Nobody is out of its reach: every pulse hit all five. Our script does the same (`spell_den_of_nalorakk_rumbling_ward`).
- Who strikes it: the damage dealers' cleave. Of the casts that name a target few name the Rumbler (+24: 30 in 106 s, 11 the Shaman's); it is the last of the pack to die in four of five.

## Ours

| question | answer |
|---|---|
| does the guide carry it | no: route pulls 21 and 22 have no `into`. Pull 22: i1903fe left it out for the tank. Pulls 26-28 belong to Nalorakk: 26 is fought before 27, 28 is Loa Speaker Nanea |
| can a leftover come along | only one dying within `Bot.Dungeon.WalkOnLeftoverSeconds` (4 s); an overlap ends before a pull with a boss (`BesideOf`) |
| strike order with a policy | on this base a carried creature is unknown to the target lane. `slice/i1903fk` 4301fa94002 adds it: boss first, the pack dies to the cleave, as in the references. Taken as is, nothing built here |
| does that hold the Warrior, Rogue and Feral on the Rumbler | no, on the boss. Only if the Rumbler came along would striking it first be better: ward gone after 20 s, +24, x0.85: 0% instead of 100% |

i1903fk's README says `keys` has a lower bound only. The grammar has `keys MIN[-MAX]` (`BotDungeonRoute::CarriedInto`).

## Glacial Torment 1235549 (`torment_members.py`, `torment-members.txt`)

A member that carries it 16 s takes 9 ticks, 4.67M before reduction at +24, over a pool of 1.1M. Three ran out: a Demon Hunter (+22, with Blur) and two Warriors: +24 took 3.36M in Die by the Sword at 3.5 s and Spell
Reflection, healed 3.24M, lowest 54%; +22 no defensive, healed 3.23M, lowest 59%. Tick size 390, 429, 472, 519, 571k at +21 to +25.

| what we had | cause | now |
|---|---|---|
| dispel order | `PlanDispels` served the oldest need; three applied at once are the same age, so the first found went first | among auras that take 20% or more, the bearer they leave the least health goes first |
| Cloak of Shadows | the healer's order could go to the rogue in the same moment | a ready Cloak has 600 ms before the healer is ordered; its row is general: a magic aura worth 60% or more of the rogue's health |
| who will be cured | nothing knew it | `ProjectRemovals`: each application gets the time the plan expects it gone, or none |
| defensives for a lost Torment | `self_deadly` looks 6 s ahead, so a row starts once the health is going; no timed order, an aura has no driver entry; `defensive_held` kept Die by the Sword and Barkskin for Frozen Tempest | `BotAuraLoss.h`: an aura nobody removes is a loss to its end. `aura_lowest_pct` starts Die by the Sword, Barkskin, Astral Shift; the hold counts the same number |
| Defensive Stance | only in gathers and raid damage windows | also while auras take 60% or more of the warrior's health |

What the others have: Survival Instincts stays for Frozen Tempest. Detox 218164 cures no magic, Tiger's Lust no damage aura, a health potion follows the 25% rule. Stoneform and Shadowmeld need
other races. Healing Tide Totem on the first Torment saves nobody and leaves the Shaman lower (replay); the raid cooldown plan is unchanged.

## Frenzied Regeneration 22842 in Cat Form (`frenzied-regeneration-cat.txt`, `feral.stage`)

- In Cat Form 768: result 0, aura 22842 on, form kept. Empowered Shapeshifting 441689 effect 0 (aura 275) passes the form check. No fix needed.
- One charge in 36 s before haste (SpellCategory 1568): the casts after the first are refused (`NOT_READY`) until it is back.
- The core also takes it in no form at all, with no cost seen. Whether retail does is not known; not changed.
- The 40 Energy were not checked on the server; `affordable(22842)` reads the same cost function as the cast.
- The row stands after i1903fc's Bear Form rows and waits while the next hit is one of theirs (`projected_loss_pct(1400) < 20`, `party_hit_ms(60)`), so those keep the charge.

## Replay (`replay.py`, `replay.txt`)

i1903fh's model and healing rule, 200 draws a row, fights with a death. Different from i1903fh: 9 ticks for 8, the dispel order and defensives answer the health in the walk, one charge
of Frenzied Regeneration. +24, healing x1.0 / x0.85:

| | with the Rumbler's ward | without it (our plan) |
|---|---|---|
| before | 9% / 100% | 0 / 0 |
| least left dispelled first | 0 / 100% | 0 / 0 |
| defensives at the start of a lost Torment | 7% / 100% | 0 / 8% |
| Defensive Stance through a Torment | 0 / 100% | 0 / 0 |
| Frenzied Regeneration in Cat Form | 0 / 100% | 0 / 0 |
| all four | 0 / 100% | 0 / 0 |
| ward of the first 20 s only, before | 9% / 68% | |
| ward of the first 20 s only, all four | 0 / 0 | |

- The defensives alone lose the Feral in 8% of fights at 180 s: its Barkskin is missing at that Tempest. With all four it does not happen; in the code `defensive_held` also decides, which the replay does not model.
- At x0.7 the tank dies at 40 s in nearly every +24 fight, with or without the changes: the margin there is the tank's.

All four, by key level, ward carried, healing x1.0 / x0.85 / x0.7: +20 0/0/0, +21 0/0/0, +22 0/0/39%, +23 0/0/100%, +24 0/100%/not run. Without the ward 0 at +20 to +23 at all three.

## Carry or not

| | saves | costs | decision (proposed) |
|---|---|---|---|
| Terra Rumbler, rest of pull 21 | at most 17 s: 12.0M health and one 4.9M shield at our 0.97M/s | at +24 every fight at x0.85 | never: kill it in pull 21, as now |
| route pull 22 | 33-57 s (i1903fe) | only the tank's; to the other four it is the column without the ward | +19 to +23, not +24 |

`carry-22.guide.diff` has the line `into 244100 keys 19-23`, on top of `../i1903ea/den-of-nalorakk.guide.diff`. +19 is the lowest level read that carries it. +23 is where the whole pack, the
Rumbler included, costs nobody at x0.85. At +24 the tank is the open question: boss and pull 22 land 0.61M a second on it (`bot_gather_incoming`), under i1903fk's limit of half its
health; i1903fe's older archives had 13 deaths in 29 windows at 0.5 to 0.8M.
**It must not land before** `../i1903fe/carry-from-afar.patch.txt` (never built) and `slice/i1903fk`: without the first, pull 21 gathers the pack early. Our +24 party is not affected.

## Checks

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903fo` | builds, boots, runs the tree |
| `tests/run-offline-tests.sh /tmp/fo-t` | 738129 assertions in 497 cases pass; new: `BotAuraLoss.cpp` (2 cases), 3 cases in `BotDispelOrders.cpp` |
| `boot.check` | 6 of 6 (`boot-check.txt`): 53 `did not pass Validate` as at the merge, 0 `Missing name` |
| `DBErrors.log` against the boot of the merge alone, GUIDs removed | no new line |
| `compile_dsl.py --verify-migrations`, `dslcheck.py --check-engine`, four `tools/tests/dsl*` | pass; 13 no-owner findings, as before |
| `wow-sql-migration check` / `bot-state-teardown.py --ref slice/i1903fo` | `verdict: ok` / 0 findings |
| both guide diffs | the first applies on the root repository, the second on top of it; compiles with `--offline` |
| staged bot | deleted, 0 rows in `characters` |

`../i1903fh/boot.check` line 4 looks for the old Cloak of Shadows row and fails here on purpose; line 3 of `boot.check` replaces it.

Merging (`git merge-tree`): `slice/i1903fd` conflicts in `103_feral.dsl` and `BotDispelOrders.cpp` (tests), the others in generated rotation SQL, i1903fk also in
the guide SQL `2026_12_21_04_characters_bot_dungeon_guide_den_sentinel.sql`, i1903fi also in `BotGatherCapacity.cpp` and `.h`.

## What it cannot show

- That our party lives, or that a bot casts any of these rows in a fight. The rows parse and load; none was seen firing.
- The Warrior's shares of a tick are read off two logs; the healing rule was chosen after seeing results (`../i1903fh/README.md`), so percentages are weak and the order of the rows is the finding.
- The party's healing rate `aura_lowest_pct` counts is learned in the gathers and is 0 before that, which starts the defensives sooner.
- Tank survival: the tank takes the reference Brewmaster's hits and healing.

## Numbers for one later party run, +24

| what | command | expected |
|---|---|---|
| creatures at the Sentinel's pull | `telemetry <slice> encounter <id>`, damage taken by ability | no Rumbling Ward 1296519 |
| first dispel of each Torment | `sqlite3 -readonly DB "SELECT t, guid, type, payload FROM event WHERE subsystem='Combat' AND feature='dispel' AND payload LIKE '%1235549%' ORDER BY t"` | the Warrior or the lowest member, not the Outlaw while Cloak is ready |
| ticks a member takes | the same database, hits of 1235549 | 1, 5 and 9; 1 on the Outlaw at the first and third |
| defensive on the 9-tick member | casts of 118038, 22812, 108271, 386208 | within 2 s of the application |
| Frenzied Regeneration | casts of 22842 while 768 stands | 2 or more in the fight if the Feral falls to half health |
| deaths | `encounter_death` | 0 |
