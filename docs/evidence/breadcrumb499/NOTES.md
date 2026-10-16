# item 499 - breadcrumb prerequisites (slice slice-bc499)

Migration: sql/updates/world/master/2026_10_16_01_world_world_breadcrumb_prereqs.sql
= `tools/quest-prereqs/quest-prereqs live emit-sql` verbatim (46 UPDATE, 7 REVIEW; the slice ledger
gave only 39 UPDATEs, so the live ledger was used as the brief allows). Not hand-edited.

## Acceptance
1. `./dev-loop.sh --stack slice-bc499 --sql` -> Server.log: `Applying update "2026_10_16_01_world_world_breadcrumb_prereqs.sql" 'B7029C8'`; no DB error naming 26854/28567.
2. world.quest_template_addon: `26854 0 0` and `28567 0 26854`.
3. `quest-prereqs slice-bc499 classify --list breadcrumb | grep -c 26854` -> 0.
4. Bot Kelvar (dwarf shaman, lvl 12, guid 50) on the Loch Modan guide, Bots.log:
   `Bot 'Kelvar' accepted quest 26854 (quest level 12, bot level 12)`, then
   `turned in quest 26854 at gameobject 'A Dwarven Corpse' ... 1700 xp`;
   character_queststatus_rewarded has (50, 26854). bot_problematic_quests rows for 26854 are all
   from 2026-10-13/14 (inherited from the template); none new.

## How the bot was put on the guide (surprising bits)
- `.bots goal <bot> leveling` is goal id 1 and does NOT quest here; use `questing` (id 5). The skill doc is stale.
- The router did not pick Loch Modan (it chose Waking Shores). I parked the bot (`.bots logout`),
  UPDATEd characters.character_bot_route (guide_key=`Leveling Guides\Classic (1-70)\Eastern Kingdoms\Loch Modan (5-70)`,
  step=1, goal=5, giveups=''), `.bots login`, `.bots goal questing`, `.bots teleport Kelvar creature 1960`.
- Pool cap (Bot.AutoLogin.Max=8) logged an explicit `.bots login` out again ("online beyond Max");
  I raised Min/Max to 40 in the slice's configs/bots.d/bots.conf (slice only, not in the tree commit).
  `dev-loop --force` said "nothing to deploy" and did not restart; `docker restart wow-slice-bc499-worldserver` did.
