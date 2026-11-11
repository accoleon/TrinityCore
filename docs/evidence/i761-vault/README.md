# i761-vault: the Vault of Memory sub-chain 83271 -> 83286 -> 83315

Slice `slice-i761`, branch `slice/slice-i761`. Guide data: compiled by the patched compiler (`root-tools.patch`,
run from a scratch copy of main's `tools/guide-compiler` with `DB_CONTAINER=wow-slice-i761-db
import-routes.sh --compile`): `import-summary.txt` (207397 rows, `gossip_option_id rows: 9596`).

## Acceptance (`acceptance.check`, `observe slice-i761 check --since-boot`): 13/13 PASS

Staging (console): `.bots create Vaultfour 3 1`, `mode staged`, `goal none`, `character level 80`,
`bots quest Vaultfour reward 79328`, `bots teleport Vaultfour 2469.1 -2200.7 181.75 2552` (Moira), `goal questing`,
`bots guide stage Vaultfour 33 Leveling Guides\The War Within (70-80)\Story Campaigns\The War Within Campaign`
(04:17:38Z). The brief's order (stage, then place) was tried first: staged in Coldridge, the bot plans from there,
stops `no_route` and parks, and its next login drops the side-guide cursor ("is a side guide, dropping the cursor").
So the bot is placed first with its goal off, then staged online.

`events-vaultfour.txt` (event store): 83271 accepted at 214917; Dagran gossip `gossip_option_id 122851,
picked_by step_gossip_id, credited`; 226017 then 226020 credited, the 226020 credit at (2035.5, -2454.5, -389.0) =
the 454773 arrival (Vault of Memory 49.76,56.17; UiMap 2367 x 1914.8..2190.2, y -2662.0..-2249.0; the probed floor);
83271 and 83286 turned in at 226040 in the vault (z -389), 83315 accepted there and turned in at 214917 at 04:18:01Z
(23 s of run). The exit: `uses teleport object 'Waygate the Upper Floor' (entry 453183)` then `took the teleport
object out: now at map 2552 (2464.6, -2161.5, 182.5), area 15381`.

## Counterfactual (`counterfactual-lines.txt`, base binary 66eede7400, no migrations)
`step 33 quest 83271 is dead (no_starter: accept quest 83271: no starter relation row)`, then `route stop: no_route`;
0 rewarded rows for the bot (`vaultcf_rewarded 0`).

## Gossip pick by id, blank id (`blank-step34-lines.txt`)
Step 34's two rows set to NULL in `bot_guide_step` (restart, `Bot.Questing.Debug = 1`), fresh bot Vaultblank:
`'Dagran Thaurissan II' (entry 217859) offers no scripted gossip option (menu 90531) for quest 83271 (step gossip
option 0)`. Restored to 122851 before the acceptance boot.

## z probes (`.bots position` on the slice, "ground: vmap")
The Archive (area 15381) 182.50 at Dagran/the waygate; Moira 181.75 (area 15046). The vault is WMO 16115 under the
ADT (86.55 at 2023,-2455; a vmap ceiling at -213.98): floor -389.10 at Brinthe/the console, -389.02 at the arrival,
-392.02 at the exit, each with a navmesh poly within 2 yd. WMOAreaTable 124710 "Vault of Memory" has AreaTableID 0,
so the terrain area there stays 14717.

## Gossip ids vs the Zygor source (oracle)
ZygorLevelingCommonTWW.lua: `Select _"I'm ready."_ |gossip 122851` (step 34), `|gossip 122852` (35), `|gossip 122926`
(38); `bot_guide_step.gossip_option_id` = 122851 (both step-34 rows), 122852, 122926 (acceptance line 18).

## Rerun at 95a9b6f3c5 (review fixes: 3D + navmesh-reached exit object, 90 s walk bound; waygate script after 83271 rewarded)
Guides imported with the committed `tooling/i761` @ 33fdead `import-routes.sh --compile` (`import-summary.txt`,
`gossip_option_id rows: 9596`), then a restart so the worldserver loads them.

**Acceptance (`acceptance.check`, retargeted to bot Vaultfive): 13/13 PASS.** Staging as before: `bots create Vaultfive 3 1`,
`login`, `mode staged`, `goal none`, `character level Vaultfive 80`, `bots quest Vaultfive reward 79328`, `bots teleport
Vaultfive 2469.1 -2200.7 181.75 2552`, `goal questing`, `bots guide stage Vaultfive 33 ...The War Within Campaign`
(05:11Z); `took the teleport object out: now at map 2552 (2464.6, -2161.5, 182.5), area 15381` 24 s after staging.

**Counterfactual (`counterfactual-surface.check`): 5/5 PASS.** Bot Vaultsurf at (2150, -2320, 154) map 2552, staged at
`Intro & Isle of Dorn (Full Zone)` step_order 133 (bot_guide_step.id 147092, accept 80456 at starter 219437, point
(1963, -3068), 771 yd 2D). Picked by:

    SELECT s.guide, s.step_order, s.id, s.quest_id, ROUND(s.world_x) x, ROUND(s.world_y) y,
           ROUND(SQRT(POW(s.world_x-2150,2)+POW(s.world_y+2320,2))) d2, qs.id starter, ROUND(c.position_z) cz, a.PrevQuestID
    FROM characters.bot_guide_step s JOIN world.creature_queststarter qs ON qs.quest=s.quest_id
    JOIN world.creature c ON c.id=qs.id AND c.map=2552 LEFT JOIN world.quest_template_addon a ON a.ID=s.quest_id
    WHERE s.action='accept' AND s.map_id=2552 AND s.guide LIKE 'Leveling Guides%Isle of Dorn (Full Zone)'
      AND SQRT(POW(s.world_x-2150,2)+POW(s.world_y+2320,2)) >= 300
      AND SQRT(POW(c.position_x-s.world_x,2)+POW(c.position_y-s.world_y,2)) < 30
      AND COALESCE(a.PrevQuestID,0)=0 AND NOT EXISTS (SELECT 1 FROM characters.bot_guide_step_defect d WHERE d.ref_id=s.id)
    ORDER BY s.step_order LIMIT 15;

Staging: the first `goal questing` re-planned the bot's stale Dwarf Starter cursor (`route stop: no_route ... to map 0`) and
parked it before the stage; a second `login`, `teleport`, `guide stage` (05:17:22Z) took. In the 5 min after staging:
0 `Bot 'Vaultsurf'.*teleport object` lines (baseline on 39c05fc4e2: 17 from this position), first trip line
`travelling by air: 998 yd, cruise z 344 (start z 154, target z 262)`, `landed at 1959,-3056,155` (step 133's point), and
`.bots position` (838.0, -2491.8, 23.4) at 05:22Z. Optional client check (waygate after 83271 rewarded): not run; the
slice was stood up without a client.
