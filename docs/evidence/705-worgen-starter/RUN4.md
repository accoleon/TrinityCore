# Run 4: 14218 cathedral cannons and the heads past it

Slice `slice-i705`, branch `slice/slice-i705`. Bots: race 22 warriors, `.bots create`, `staged` mode.
Acceptance: `observe slice-i705 check docs/evidence/705-worgen-starter/run4-acceptance.check` (10/10 PASS).
Verbatim lines: `run4-lines.txt`. Raw logs and the event store: `RAW-WINDOWS.md`.

## Bots and staging

| bot | staging | what it proves |
|---|---|---|
| Wolfroof | rewards through 24930/14157, `.bots teleport` to 50371, `guide stage 20`, then unstaged | 28850 unstaged (event 715), then 14154 ... 14294 unstaged |
| Wolfcan | rewards through 14294, teleport to Crowley 35552, `stage 35`; later teleports out of the cathedral pocket (`stage 44`), `stage 46` | counterfactual swarm deaths at 14218 on the base build |
| Wolfcbt | rewards through 14294, teleport to 35552, `stage 35` (fixed build) | 14212 -> 14218 -> 14221 with no death, then 14222, 14375, 14313, 14320, 14321, 14336, 14347, 14366 |
| Wolfcan, Wolfcbt | rewards 14369..14400 (+14401..14405), teleports to 36458 / 36452, `stage 88` / `stage 97` | 14401 (Wolfcan, after the fixes) and 14465 (Wolfcbt, before phase 184) |
| Wolfride | rewards through 14293, teleport to Godfrey 35906, `stage 33` | the 44427 click from 5-7 yd (`handled false`) and after the fix (`handled true`), then 14212/14218/14221 |
| Wolffresh | none (fresh, unstaged) | 28850 unstaged; stopped at step 100 (14212), level 6 |

The teleports into the 14218 cathedral and past the 14293 Rippers are GM staging.

## Heads

| quest | class | cause | fix |
|---|---|---|---|
| 14212 | real | Torched Bloodfang Stalkers 35229 (Throw Torch 67063: threat + damage + DoT) chase the rider to the cathedral and kill a level-6/7 bot. | Stalker SmartAI id 3: spellhit 67063 -> despawn 3000 ms (RoleplayCore `npc_bloodfang_stalker_35229::SpellHit`). |
| 14212 (walked in) | real (bot) | Crowley's Horse 44427's spellclick casts self-range 67766 between horse and clicker. The bot clicked from up to 5 yd past the combat reaches, so every click failed. | `DriveVehicleLeg` walks into the click spell's own range (`IsWithinCombatRange(bot, GetMaxRange)`). |
| 14218 | was the run-3 counterfactual | Rebel Cannon 35317 (vehicle 470, spell 67279 -> 67278) already credits on the tip. | Cannon script `npc_gilneas_rebel_cannon`: rooted, evades on exit (LoA SmartAI 35317 ids 0-1), burns stalkers within 4 yd (RoleplayCore `npc_rebel_cannon_35317`). Condition 13/7/67278 -> 35229 (LoA). |
| 14221 | cascade | Turned in once 14218 was. | - |
| 14222 | real | (a) Northgate Rebels 41015 stood idle. (b) A bot's death revive moved 30 yd off the z 29 terrace to the z 10.7 floor below, a pocket it never left. (c) Nothing cast Last Stand Complete 72799, so the bot never reached Duskhaven. | (a) LoA SmartAI 41015: OOC 2 s -> attack the closest Frenzied Stalker within 40 yd (radius derived; LoA's row has max range 0). (b) `ReviveAwayFromCamp` takes the offset point only when the corpse walks to it (PATHFIND_NORMAL, length <= 2.5x offset). (c) `npc_lord_darius_crowley_last_stand` (35566) casts 72799 at the 14222 reward (RoleplayCore). |
| 14375 | real | King Genn Greymane 36332 (giver and ender) had no spawn. The turn-in-type quest was accepted and never handed in. | LoA spawn 375757 at Duskhaven. `IsPureTurnInQuest` also takes a quest whose creature starters are all its enders, as the questgiver offers it to a client. |
| 14320 | cascade | Turned in at gameobject 196394 once 14375 was. | - |
| 14366 | real | Phase 182 (68482) had no spell_area row. Prince Liam 36140 (14347/14348/14366 giver) and the invaders were invisible to a player; the bot saw Liam only through `PhaseBotInto`. 14347/14348 were one-of-a-group. | spell_area 68482 from 14321 rewarded to 14386 (RoleplayCore Gwen Armstead adds it at the 14321 reward; end derived = phase 181's end / phase 183's start). Forsaken Invader 34511 respawn 60 s (LoA). ExclusiveGroup 0 (LoA). |
| 14401 | real | Group 14401 (14401/14404/14416) and 14400/14406 were one-of-a-group, so 14401 was declined. Nothing dropped Chance the Cat 49281. Lucius 36461 was immune to players. | ExclusiveGroup 0 (LoA). Lucius loot 49281 100% (LoA), respawn 60 s (derived). IMMUNE_TO_PC dropped (LoA's script lifts it after the cat scene, which is not ported). |
| 14465 | real (data), open (route) | Queen Mia 36606 (ender) is in phase 184 (69077), which nothing granted. | spell_area 69077 from 14465 taken to 14466 rewarded (RoleplayCore's commented Mountain Horse adds it at the ride's end; start derived). Wolfride then stopped 16.8 yd short of Mia (`Travel.blocked`, `hop_failed`). Wolfcbt and Wolfcan had reached her through `PhaseBotInto` before the row. |

## Open past this brief

- 14368/14369/14382 (step 62, Forsaken Catapult 36283 `|invehicle`): Wolfcan and Wolfcbt idled at (-2015, 2615, -2.2).
- 24438 "Exodus": objective creature 44928 (Stagecoach Carriage) has no spawn (`objective_no_credit`); step 248's walk from the manor to the carriage is `hop_failed`.
- 14222 still kills some bots 3 times (Wolfride `step_kills_bot` before its staging past it).
- Wolffresh: after slice restarts cut its 14212 ride (11/30), the retry stands at 44427 with no click event within 4 min.
- 14465: no Mountain Horse 36540 ride. `npc_mountain_horse` in LoA is the 14416 horse, not the 14465 one.
