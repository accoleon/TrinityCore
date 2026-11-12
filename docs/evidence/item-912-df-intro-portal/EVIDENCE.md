# Item 912: Dragonflight Chromie Time intro reaches the Waking Shores (slice-i912)

Binary 07a34ee0a14a (slice/slice-i912). Check: `tools/observe/observe slice-i912 check --since-boot acceptance.check`
(7/7 PASS). Key lines with archive line refs: `excerpts.txt`; raw windows: `RAW-WINDOWS.md`.

## Run 3 (binary ce2607d0d9): a fresh bot from creation to 67700's turn-in
Check: `tools/observe/observe slice-i912 check --since-boot acceptance.check` - 15/15 PASS for Lfdtwelve (30/1),
staged only with `.bots create/mode staged/login/chromietime df` and one `bots logout`/`bots login` right after 66589
was accepted. Lines: `excerpts.txt` (Run 3); raw windows: `RAW-WINDOWS.md` (Run 3).
- Cataloger Wulferd 189765: TC's only spawn (guid 9000008, phase 19121) stood at the Trade District point; the guide
  and wowhead's two other points are the harbor. 19121 is the only phase that shows him for 66589, so the row moved
  to the harbor (-8395.46, 1149.54, 18.03) instead of a second spawn. Credit: step 19 (talk, quest 66589/3).
- 66589/72240 completion left the bot outside Toddy Whiskers 189077's phase 19176 (no area change at the harbor):
  `Quest defect (quest 66589, reason target_phased ...)`. quest_objectives_completion_effect UpdatePhaseShift rows
  for 429652/429653/429654/431790; 66589 and 72240 then turned in to 189077.
- Travel defects the fresh bots hit on the intro's Stormwind steps, each fixed and then passed by Lfdtwelve:
  a vendor detour (Tannec Stonebeak 43768) cut a flight leg mid-air (BotVendorMgr skips while IsFlying); the flight
  from the flight master's tower to Pathfinder Jeb was refused 'vmap obstacle on the cruise line' (PlanFlightLine
  now tries +40/+80 yd; launched at cruise_z 189.7); a leg cut short by the forced relog stayed Done for its target,
  so the bot walked and could not climb the tower (TryFlyTo plans again beyond 20 yd from the target).
- 66596: SmartAI on Khadgar 193450 casts 382634 (movie 962), objective 429749 (184776). Portal: `used gameobject
  'Portal to the Dragon Isles' (entry 466766)`, `MAP CHANGE 0 ... -> 2444 ... spell 464137`, 67700 objectives
  429236..429240 credited, turned in to 189022 (Guide.quest.turned_in entry 189022).

## Finding
- `BotGuideMgr::GetNextRoute` judged the Chromie Time step-3 jump target 'Intro & The Waking Shores (Story Only)'
  by its majority map (2444); the guide starts on map 0 (Wrathion, Stormwind). With `BotGuideRoute::StartMapId`
  (first located step) the jump is taken on map 0: two fresh Lightforged Draenei level-10 bots in Chromie Time 16
  log `advancing to next guide '...Intro & The Waking Shores (Story Only)' (505 steps) (step jump)`; 0 lines
  `is on map 2444 but the bot is on map 0 and no route matches that map` in every Bots.log of the run.
- World migration 2026_11_12_03 (portal 466766 at the docks, spell_target_position 464137/0, Toddy Whiskers
  189022 + its 67700 ender row, server-side areatrigger 524020 casting 383051) and travel edge `overlay:1`
  (kind 1, 0 -> 2444, gameobject 466766): the router planned walk -> portal (edge 302) -> walk, the bot landed
  at the Wingrest camp, 67700 objectives 0 (194131) and 2 (188954, with the RP credits) were credited by the
  portal spell and the areatrigger's 383051, and 67700 was turned in to 189022 (Guide.quest.turned_in).

## Not reached by the bot's own route, and why (staged past with `.bots quest` / `.bots guide stage`)
- Step 13 (Zygor 8): 66589 is accepted at Toddy Whiskers 189602 and needs Thaelin Darkanvil 189767; neither has
  a spawn. Interaction budget spent, `step_relog`.
- Every relog drops the intro: `bot_guide_map.kind = side` for it, and `ResumeRouteCursor` drops a side-guide
  cursor for a bot below max level, then selects a zone guide (Tiragarde Sound / The Azure Span) and the
  quest sweep abandons the intro's quests (67700 with 5/5 objectives was abandoned once this way).
- Step 19 (Zygor 19, 67700 objective 1 at the docks): the guide point is at the pier end over the water; the bot
  finds the portal (`walking to gameobject 'Portal to the Dragon Isles' ... (28 yd away)`) but the walk from the
  pier end is rejected `below_ground` and `CreditGameObjectDeliveredObjective` only acts within 3 yd of the
  point, so the step neither credits nor times out. Staging step 21 at the docks lets the router take the portal.
