# Worgen Starter (map 654) give-ups

Slice `slice-i705`, guide `Leveling Guides\Starter Guides\Worgen Starter`. Bots are created with `.bots create`
(race 22) and set to `staged` mode.

- `counterfactual-lines.txt`: the unfixed bot code (`BotQuestMgr.{cpp,h}` from `0fd7cea726`, the slice base).
  Fresh `Cfwar` (warrior) and `Cfrog` (rogue). Cfrog is staged at step_order 6 after it accepts 14098.
- `afterfix-lines.txt`: the fixed build `5156778dea`. Fresh `Wolfpri` (priest) runs from L1 untouched.
  `Wolfwar` (warrior) is teleported onto Crowley's roof twice. That teleport is GM staging past the 28850
  head, so that the 14154 fix and the heads after it can be reached.
- `acceptance.check`: `observe slice-i705 check` on the migration, the counterfactual ledger rows and the
  heads that remain.

## Fixed heads

| quest | baseline give-up | cause | fix |
|---|---|---|---|
| 14094 Salvage the Supplies | `objective_unreachable`: objective total 2 after 900000 ms of travel, guide point (-1478, 1413) 4 yd away | The guide's click object 234563 has no spawn on map 654; the crates are 195306 (19 spawns, phase 170). `DoClick` falls back to `DoHint`, which walks to a 195306 crate about 20 yd away. On the next tick the bot is pulled back to the empty point, and the two keep alternating. | `DoClick` latches `ClickAbsentStep` once the point is reached empty, so the hint fallback keeps the step. |
| 14098 Evacuate the Merchant Square | `objective_no_credit`: objective total 0 after 180000 ms | Door 195327 has lock 1944, whose key is spell 67869 Knocking (LOCK_KEY_SPELL). A client click casts that spell at the door. `GameObject::Use` skips the lock spell, so no Frightened Citizen is summoned and 35830 is never credited. | `DoClick` stops moving, casts the lock key spell at the object and holds the step while the cast and its credit land. It then goes to the next closed door until the quest completes. |
| 14099 Royal Orders | `quest_declined` (cascade: needs 14093 + 14094 + 14098) | - | Passes once the two fixes above are in. |
| 14154 By the Skin of His Teeth | `kill_no_target` (Wolfmag, build 111ecc164e63+) | The quest has no objectives and has QUEST_FLAGS_COMPLETION_EVENT. Its event is 68218 (periodic 119 s, which fires 66915 QUEST_COMPLETE 14154), and nothing applies 68218. | Migration `2026_10_27_02_world_worgen_14154_source_spell.sql` sets SourceSpellID 68218. `DoKill` holds while the accept spell of a completion-event quest is still running. |

## Remaining heads

- **28850 turn-in, plus the accept/turn-in of 14154 and 26129.** All three are at Lord Darius Crowley
  (35077, spawn 376582, z 52.37), who stands on a roof. The navmesh has a poly there, but the path from the
  street is PATHFIND_INCOMPLETE and ends on the ground below at z 18.7. The ledger reason
  `turnin_ender_phase` is wrong: `DiagnoseTurnInFailure` searches `FindNearestCreature(entry, 150, false)`,
  which finds only dead creatures.
- **14293 Save Krennan Aranas.** `quest_item_missing`. The vehicle event has no script: 35905 King
  Greymane's Horse has VehicleId 0, no spawn and no script.
- 14320, 14366, 14401 and 14465 come after 14293 in the chain and are not reached.

## 14293 port and the heads after it

- The scripts for 14293 come from RoleplayCore's `zone_gilneas_city1.cpp`: King Genn Greymane's accept
  hook (68232), King Greymane's Horse 35905 (both waypoint legs, the jump, the eject), Krennan 35907 (seat 2,
  84275) and 68219 Rescue Krennan. Migration `2026_10_27_03_world_worgen_14293_save_krennan.sql` sets their
  ScriptName rows. Cast from the vehicle bar, 68219's KILL_CREDIT targets the horse, so the script credits
  the rider instead.
- 35905 has `VehicleId` 0. No sourced value exists: not in the world DB, DB2 or any third-party core's SQL.
  Without a vehicle kit, 68221 cannot seat the player, so 14293 still ends in `quest_item_missing`
  (Wolfpri, build a4c95700e021).
- 14294 (Lord Godfrey 35906): Godfrey is spawned with PhaseGroup 367 (phases 171/172). No `spell_area` or
  `phase_area` row on map 654 grants phase 171 or 172 (59074 or 59087), so Gilneas City's phase progression
  after 14159 is missing. Bots only reach King Genn Greymane 35550 (PhaseId 171) through
  `BotQuestMgr::PhaseBotInto`. That function reads only `PhaseId` (a PhaseGroup spawn counts as unphased),
  which is why Wolfhun times out at step 94: "giver 35906 not in range".

## Vehicles and Gilneas phases (LoA 5.4.8 world DB as the source)

- `2026_10_27_04`:
  - VehicleId 494 (35905) and 463 (35231).
  - Horse spellclicks.
  - The `spell_area` phase progression 171..191 for zone 4714/4755.
  - 49416 held from 14159 to 14222.
  - The existing 59073, 49416 (area 4756) and 68630 rows are kept.
- `2026_10_27_05`: Krennan Aranas Focus 195660. 68219 needs spell focus 1630, and no source spawns the
  object, so its point is derived from Krennan's own spawn (376850).
- `2026_10_27_06`: `summon_properties_addon` 3552 = RideSpell. Without it, 68221 never seats the summoner.
  Every other user of 3552 also carries an aura-236 spell.
- `2026_10_27_07`: 14212 Crowley's Horse.
  - The 44427 click spell 67766 (gated on 14212) and the Throw Torch target conditions.
  - The 35231/35230 SmartAI plus waypoint path 35231.
  - 35229's spellhit credit 35582.
- Bot side (BotQuestMgr):
  - `UseQuestVehicleSpell`: while seated, cast the vehicle's own spells at the open objective. The targets
    are the objective entry, its KillCredit creatures and the spell's implicit-target-condition entries.
  - `DriveVehicleLeg`: an `|invehicle` leg spellclicks a vehicle that accepts this bot, then holds while
    seated.
  - `DriveControlledVehicle`: a vehicle the bot's seat charms is driven to the step's point and left there.
- `run3-lines.txt`: 14293 is accepted, credited by 68219 from the horse, and turned in. 14294 is turned
  in. 14212 is credited by Throw Torch from Crowley's Horse.
- 14212 is not turned in. On the cathedral steps at (-1540, 1573), Tobias Mistmantle's point, the bot dies
  to the Bloodfang Stalkers (35229, PhaseGroup 460) that follow the ride. After the revive, the walk back
  up the steps stops with `hop_failed` 24-49 yd short. The guide z is 20; the steps are at z 28-29.
