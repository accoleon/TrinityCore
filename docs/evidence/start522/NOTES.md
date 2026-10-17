# Item 522 - Earthen / Haranir / allied DK start maps

## Done
- C++ park exit: `BotQuestMgr::TryStartParkExit` (BotQuestMgr.cpp, before `EnsureStarted`), called in `UpdateBot` after `EnsureStarted` when `state.Finished`.
  Key `Bot.StartParkExit.Maps = "2739 2694 2297"` (bots.conf block in `bots.conf.block.txt`; the slice conf is outside the tree, port by hand).
  Destination = item 519 `Bot.StartFastForward.Alliance/Horde` (`GetStartFastForwardConfig().Dest[team]`), no coordinates duplicated.
  Clears the in-memory route cursor with `sBotMgr->SaveBotRoute(guid,"",0,"")`: **without it** `ResumeRouteCursor` (reads `BotMgr::_botRoutes`, not the DB) resumed the finished start route, the bot hearthed back to its homebind on the start map and ping-ponged (seen with Scharan, 2 park exits). The DELETE of `character_bot_route` alone does not clear that cache (same latent pattern in `TryStartFastForward`, item 519; not touched).
- Allied DK 58877: already works. `smart_scripts` 163016 event 22 (receive emote 59 kneel) -> action 33 credit 162798 exists; the bot kneels (BotQuestMgr.cpp ~9225, item 506). The live ledger row is stale/pre-506. Startcheck race 34/6 PASS 49 s; 58877+58902 rewarded for guid 173.

## Not sourced (ledger rows stay; no bot-only skip added)
- Earthen 83328/79201: world DB has **0 creature and 0 gameobject spawns on map 2739**; objectives are creature credits 222568/9/70 ("Kill Credit [DNT]", no template script); `wowdb2 quest` shows no ItemSparse.StartQuestID/spell quest-start; no GO/NPC named Analysis Interface in templates. Starter would be a console object/NPC spawn that does not exist in this DB; wowhead returns 403 from here, so no verified spawn/entry. Needs the retail console entry+position (guide point 1434,-24).
- Haranir 90958 obj 462388 item 246129 ("Outsider's Gear", proxy item): only source is spell 1241001 "Create Item - Outsider's Gear [DNT]" (SpellEffect 1239737, Effect 24). Nothing in smart_scripts/spell_script_names/npc_spellclick/gossip references it. Trigger (the "Mysterious Voice" scene/GO) unknown offline.

## Item 3 (successor not taken)
Earthen/Haranir `bot_guide_next` -> Chromie Time is on map 0/1; `EnterRoute` path at BotQuestMgr.cpp ~4345-4375 requires `CanTravelTo(bot, offMap)`; log shows "cannot travel to map N ... no travel mode crosses" for start maps (no portal/taxi), so the successor is refused and route parks. Not fixed separately: the park exit teleports instead, then normal selection runs (Tiragarde Sound chosen, not Chromie Time, because Chromie Time is excluded/finished or refused at level 10 - not investigated further). Bad position (-8173,800 on map 2739) not reproduced: slice shows the correct map after exit.

## Acceptance (slice-start522, AutoLogin 0)
1. race 85: startcheck within 200 -> FAIL (route needs ~460 s: each unsourced accept step times out 180 s). With the exit: log `Bot 'Scifbqnahvw' start park exit: route '...Earthen Exploration Leveling (10-71)' parked on start map 2739; teleporting to X: -8196.3 Y: 745.3` and the bot is in `Tiragarde Sound (10-70)` in `bots list`. A within-590 startcheck run overran its own window (exit 1 at 590 s) but the exit fired at ~460 s.
2. race 86: same (`Scigbwoxgwp` Haranir Starter -> hub -> Tiragarde Sound).
3. race 34 class 6: `PASS 34/6 bot Scdk after 49s: map 0 (-8196.2, 745.4, 76.5) online`.
4. quests: only DK (guid 173: 58877, 58902); Earthen/Haranir not rewarded (unsourced, above).
5. Already-parked: slice restarted with Scearth/Scharan saved parked on their start maps; `bots login` -> `Bot 'Scearth' start park exit ...` then `starting guide route '...Tiragarde Sound (10-70)'`. Counterfactual (Maps = "") not run.
6. race 29/1: `PASS 29/1 bot Scvedd after 12s: map 0 (-8195.1, 751.9, 77.1) online`.
7. ASSERT count 0.
Note: startcheck creates fail when run in parallel (create race) - stagger by 30 s. Names with digits are rejected.

## Left
Earthen starter + Haranir item source (need retail data); Horde Earthen variant not checked; optional speedup: fixing the starters would remove the 180 s timeouts.
