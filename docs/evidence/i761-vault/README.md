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
