# Item 912: Dragonflight Chromie Time intro reaches the Waking Shores (slice-i912)

Binary 07a34ee0a14a (slice/slice-i912). Check: `tools/observe/observe slice-i912 check --since-boot acceptance.check`
(7/7 PASS). Key lines with archive line refs: `excerpts.txt`; raw windows: `RAW-WINDOWS.md`.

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
