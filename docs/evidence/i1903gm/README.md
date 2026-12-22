# i1903gm: loose creatures and Effigies left alone, before The Hoardmonger

Offline. Input: `i1903ea/party-run-1.sqlite`, run_id 50, twelve parties (md5 in `../i1903ea/party-run-1/RAW-WINDOWS.md`), and the
+21 to +25 reference runs. **No party has played these changes.** The slice was built and booted.

## What was found

| finding | numbers | file |
|---|---|---|
| Reference swings on anyone but the tank | 4 of 3,232; no deaths; the tank strikes about 90% of creatures first | `ref_a.txt` |
| Our swings on anyone but the tank | +20 126 of 5,675, 76 of them before the tank had hit the creature; +24 111 of 7,342, 61 before | `ours_a.txt` |
| Rune of Unleashed Fire 1286970 with no hit of the caster's own spell beside it | ours 712 of 5,260 | `ours_rune*.txt` |
| The same in the references | 1,319 casts on the player itself, no rune on an enemy | `ref_rune*.txt` |
| Effigies 245567 | 181, 305 finished casts; the 21 with three or more made 245 of them | `eff.txt`, `trace21.txt` |
| Finished casts that found no or one member in 60 yd | 143 of 305 | `eff.txt`, `cause.txt` |

The references hold no sample of what a struck member does with its tank far away.

## Why the 21 Effigies lived

| cause | Effigies |
|---|---|
| left from a wipe, or the party dead or in wipe recovery (12) | tb328 tb335 tb341 tb351 tb493 td408 td409 td410 uc340 ue340 ue345 ue346 |
| summoned behind the gather; the tank walked on and stood 37-68 yd away, inside the 60 yd (4) | tc391 tc393 tc408 td384 |
| beside the party, the living dealers on Earthwhisper Tender guard orders or only a guard ordered (5) | ua384 tc398 tc400 te398 ue336 |

- tc398 and tc400: at 332 s the party lost every target order for 23.8 s while Arms and Outlaw stood 159-184 yd away, just revived.
  The target lane searched creatures round one member only. That this member was one of the two is read from the code, no row names it.
- uc340: from 178 s on all five are alive; three or four stand at the wipe recovery's regroup spot, about 43 yd from the Effigy, their movement refused
  as owned by the run, for about two minutes and 20 finished casts (`uc340.txt`). Wipe recovery is i1903gf's subject; not changed here.
- Whether an Effigy leaves with its Spirit was not examined.

## Changes and what a replay shows (`replay.py`, `replay.txt`)

The replay counts what each rule forbids at that moment. It does not show what the fight does afterwards.

| change | replay |
|---|---|
| A rune or an item's damage proc strikes only the enemy its own spell acts on (`spell_omnium_folio.cpp`, `spell_item.cpp`) | 44 of the 86 creatures that began their fight on a member were woken this way |
| A member waits for the tank on a creature that is only flagged for the fight, or runs after the tank over 12 yd behind it and is not struck yet (`BotStandOpener::WaitsForTank`) | upper bound: 80 of 180 creatures first struck by a member, 22 of which swung at a member within 8 s. Movement and threat are not in the recording. The "only flagged" half is not replayable |
| Target orders search round every living member | the one case, tc 332 s |
| A member over 25 yd from the tank goes round unpulled creatures: follow, gate and boon walks (`BotCarryOrders::WaypointRound`), keystone runs only | the two walks into the Strikers (tc 658.8, td 716.6; six creatures) are the cases it is for. The recording has no navmesh, so the new way is not replayed; a unit test checks the geometry with one disk on approximate positions |

Two more errand cases (ub 597.5, uf 833.4) are a patrol, spawn 11000565, which came 31 and 82 yd from its spawn; the rule reads where it stands and where its walk ends.

## Not done

- The gather leaving an Effigy behind (4 of the 21), and what a struck member does with the tank far away: no rule written.
- The tank's own draw is not changed: it still never hits 87 of 681 engaged creatures.
- The order of Spirit, Tender and Effigy is i1903gn's. The cost of the wider search and the way-round on the server is not measured.

## Checks

`offline-tests.txt` (`tests/run-offline-tests.sh`), `checks.txt` (teardown, migrations, event schema, boot). `checks.txt` was written
before the second build; the stack was then built and booted at faeb1f4e739. Its `crash` line is a spell script name.
The scripts read `/tmp/gm/*.pkl`, made by `../i1903gk`'s extraction; `lib.py` holds the paths.
