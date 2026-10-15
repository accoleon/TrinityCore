# Item 529 run 1 - Telogrus Rift (slice telogrus529, branch slice/telogrus529)

## Built
- C++ `Spell::EffectTeleportToLfgDungeon` (SpellEffects.cpp, handler 227, declared in Spell.h): generic; MiscValueB = LFGDungeons id,
  destination = `lfg_dungeon_template` row, fresh instance for the caster (`TeleportTo({.Location, .LfgDungeonsId})`), no queue.
  Log: `Spell::EffectTeleportToLfgDungeon: Furybot -> LFGDungeons 1616 (map 1622, difficulty 12)`.
  NOTE: MapDifficulty 3885 exists for (1622, 12), so LFGMgr loads dungeon 1616.
- `src/server/scripts/Custom/Scenarios/TelogrusRift.cpp` (registered in Custom/custom_script_loader.cpp):
  `instance_telogrus_rift` (map 1622), `npc_telogrus_umbric` (gossip select -> step 0), `npc_telogrus_alleria`,
  `go_telogrus_void_rift` (GO 415210 -> step 2 + NearTeleport to the next area), and GM test hooks
  `.telogrus enter|speak|use <player>` (console OK; slices have no client).
  Umbric/Alleria are TempSummoned in OnPlayerEnter with Z from the terrain grid (no creature rows). Escort: Umbric leads, a leg starts when a player is within 22 yd.
- Migration `sql/updates/world/master/2026_10_14_05_world_telogrus_rift_scenario.sql` (idempotent): FIX 1 (conditions 26/10150 ElseGroup 1: quest 48962 mask 10),
  scenarios (1622,12,1410,1410), lfg_dungeon_template 1616 (1372.864, 2925, **56** (z guessed from nearby ground 55-57), o 4.712), instance_template 1622,
  Umbric npcflag 1 + gossip menu 90529 (text 32740, option 136659 'What is this place?') + ScriptNames, creature_text for 126646 / 126602 / 130919,
  smart_scripts 130919 id 4 (event 19 accepted quest 48962 -> Talk 0 = BroadcastText 142599 SoundKit 94968).

## Proof (Server.log, Logger.scripts.telogrus / Logger.spells set to 3 in the SLICE configs/worldserver.conf only)
```
Spell::EffectTeleportToLfgDungeon: spell 250798 unitTarget Furybot dungeon 1616
Spell::EffectTeleportToLfgDungeon: Furybot -> LFGDungeons 1616 (map 1622, difficulty 12)
instance_telogrus_rift: player Furybot entered map 1622 instance 1 difficulty 12 scenario yes
instance_telogrus_rift: summoned 126646 at 1372.864 2889.952 57.469048
instance_telogrus_rift: summoned 126602 at 1368 2914 54.87645
instance_telogrus_rift: scenario step 0 (id 3519) completed
instance_telogrus_rift: escort reached path point 0 / 1 / 2
instance_telogrus_rift: scenario step 1 (id 3675) completed
instance_telogrus_rift: escort reached path point 3
instance_telogrus_rift: void portal 1 spawned (alleria 126602)
instance_telogrus_rift: scenario step 2 (id 3490) completed
```
Driven with the bot Furybot via `.telogrus enter/speak/use` + `.bots teleport` (bot AI wanders, so legs were nudged by teleports). NOT verified: client tracker/screenshot,
real gossip click, real GO click, the rift phase visibility (only the condition row was written), the SMSG_SCENARIO_STATE packet (no client).

## Environment gotcha
The slice mounts the LIVE local_sql_fixes/characters, which contained `2026_10_14_04_characters_bot_travel_edges.sql` needing tables from slice/planner521
(`2026_10_14_03_characters_bot_travel_planner.sql`). I copied that file into this tree's sql/updates/characters/master but EXCLUDED it from git
(.git info/exclude) - never commit it. Commit with explicit paths.

## Derived ids / coordinates
Map 1622, UiMap 972 (UiMapAssignment 44888). World (x,y) from Zygor via tools/guide-compiler uimap_world; z = terrain grid height.
- Umbric talk 47.83,73.88 -> (1372.864, 2889.952) z 57.47 ; path p1 (1373.012,2850.792) p2 (1349.872,2843.672) p3 (1331.627,2856.577) [step 1 ends at p3]; p4 (1357.585,2838.332)
- void portal 1 (48.97,72.91) -> (1387.252, 2864.587); next area 'Follow the path' (41.30,60.12) -> (1576.970,3035.245)
- repel area (39.30,54.49) -> (1660.482,3079.745); void portal 2 (37.32,49.26) -> (1738.060,3123.800); rift close + Nhr'ghesh (28.92,40.34) -> (1870.373,3310.700)
- void portal 3 (28.89,38.30) -> (1900.633,3311.367); voidforges (29.00,27.81) (2056.235,3308.920), (28.49,21.70) (2146.867,3320.267), (26.21,24.46) (2105.927,3370.997)
- Durzaan (27.90,24.09) -> (2111.415,3333.395); exit rift to Stormwind (27.95,24.50) -> (2105.333,3332.282)
- Criteria (type 92 = game event asset): step0 crit 37328 asset 60172; step1 37282 asset 59980; step2 38503 asset 60584. Steps are completed with SetStepState+CompleteStep (Delve pattern), criteria not fed.
- Creatures: Umbric 126646 (display 79013), Alleria stand-in 126602 (display 78869; alternatives 126302/126321/127619 untested), Durzaan 126470 (130151), Nhr'ghesh 126589, Dark Manifestation 126559.
  GO templates: 415210 'Void Rift' (type 10, used for portals; 415220/415222/415223 same name; 248414 type 5), 279607 'Rift to Stormwind' (type 22, spell 258310).
- BroadcastText (hotfixes.broadcast_text; Text male, Text1 female): 143639 Alleria spire (snd 94967), 143640 up ahead (94936), 143641 I am Alleria (94937), 143642-3 Umbric (94645/6),
  143644 Alleria (94938), 143645-6 Umbric (94647/8), 143647 Alleria careful (94939), 143648/143649 power/get back, 141052 Durzaan arrival (94328), 141055 Umbric transform (94649),
  Durzaan combat 142672 142674 142659 142660 142666 142667 142668 142670, 141057 141059 141062 142691 142696; post fight Umbric 141066 143610 143612 143614 143615; 142599 accept line.

## Next (run 2)
1. REPLACE hand-timed creature_text scene with TrinityCore Conversations built from ConversationLine chains (coordinator finding): meeting 15183->15184->15185->15186->15187->15188->15432->15189 ('Look out!' yell),
   single 15152 ('up ahead'), 15129 (spire), Durzaan chain 14247.. (walk NextConversationLineID). Needs conversation_template + conversation_actors + conversation_line_template rows (see zone_ghostlands.cpp 6467/6469/6470).
   Stage 2 completes when the 'Look out!' line ends; cube explodes (void wave) then Durzaan 14247 chain. Cube object not located yet (find GO/creature by name 'cube').
2. Umbric stands in front of an animated round rift (spawn a visual) at arrival; Alleria walks to him (done: moves to 1366,2896, no visual).
3. Check whether menus 13105/13713/14510 are Umbric's retail menu before keeping new menu 90529.
4. Steps 3-9: Repel the void (area 1577,3035 -> 1660,3079, kill waves, avoid dark orbs), portal 2, close rift (kill Dark Manifestation 126559) + Nhr'ghesh 126589, portal 3, three voidforges (GO), Durzaan 126470 + exit rift GO 279607.
   Portal NPC escort teleports (Umbric/Alleria NearTeleport +3/-2 yards) already in UsePortal1; generalise.
5. Phase 10150 visibility, quest accept hook 142599, and scenario-state tracker need a real client run (--with-client): screenshot of tracker 'Stage 1 / Telogrus Rift / Speak with Umbric.'.
6. Scenario completion: leaving (entry point set by SetBattlegroundEntryPoint in the effect) + quest 48962 objective type 14 (criteria tree 61129) must be fed on scenario complete.
7. Remove the INFO diagnostic line at the top of EffectTeleportToLfgDungeon if noisy.
8. Alleria 'ForceComplete' path used `Complete(step)` which refuses when current step != expected.

---
# Run 2 (rebased onto bots d6f5d48624; the slice was rm'd and recreated with --with-client, worktree/branch kept)
## Done
- Rebased; the excluded planner copy is gone (the file now arrives from bots). `wow-sql-migration check` ok.
- Dialogue = Conversations from the DB2 ConversationLine chains (migration 05, ids 905291-905293 = the free block beside gossip menu 90529; max existing Id was 31006):
  905291 -> line 15152 (143640 'There, up ahead', played 4 s after arrival unless the gossip was taken first), 905292 -> 15183 chain
  (143641 A, 143642 U, 143643 U, 143644 A, 143645 U, 143646 U, 143647 A, 135512 'Look out!' A, ChatType 1 on 15189 - UNVERIFIED that 1 = yell),
  905293 -> 14247 chain (141052 D, 141053 A, 141057 D, 142672 D, 141054 A, 141055 U, 141056 A).
  Actor index 0 Alleria, 1 Umbric, 2 Durzaan (set from the instance by guid in `conversation_telogrus<>` OnCreate; no conversation_actors rows; no sniffs, so the idx per line is inferred from the speaker).
  conversation_line_template rows added for every line. creature_text for 126646/126602 removed; 130919 accept line kept.
- Flow in TelogrusRift.cpp: gossip -> step 0 complete + meeting conversation + escort walk (p1..p3, p3 = cube) -> step 1 completes when the escort is at p3 AND the meeting
  conversation ended (OnStart schedules SetData(DATA_STEP,100) at GetLastLineEndTime) -> cube GO 409025 despawned (no void-wave visual yet), portal 415210 open at (1387.25,2864.59),
  Durzaan 126470 summoned beside it, 2x Netherguard Transmogrifier 126493 + 1 Phaseblade 126491 summoned, Durzaan conversation. Portal click completes step 2 (OrderIndex 2) and teleports to the next area.
  The stage-3 half (cube/Durzaan/hostiles) compiles and is wired but was NOT run in the client or via logs this run.
- Alleria entry 126602: data check - 126321 has npcflag 3 + faction 1733 (the quest-giver variant), 126302 display 76272, 127619 display 79506; 126602 and 126321 share display 78869
  and 126602 has no npcflag => the scenario NPC. Durzaan 126470 (Zygor/criteria kill target) chosen over 130151 (not checked further).
- lfg_dungeon_template 1616 arrival measured in the client: (1372.86, 2902.0, 57.43) via `.gps` (GroundZ=FloorZ 57.429504) - the old (y 2925, z 56) point is in the void (Chana fell and died).
  Migration now has z 57.5. Terrain-grid height at Umbric (1372.864,2889.952) = 57.47.

## Client verification (slice client, character Chana, GM acct 1; PNGs in stacks/evidence-archive-20261014/..., see RAW-WINDOWS.md)
- Phase fix: with 49787 rewarded (DB) and 48962 accepted (`.quest add 48962`), the Rift to Telogrus is visible at the spire with tooltip 'Rift to Telogrus' and the quest tracker shows 'Telogrus Rift - "Telogrus Rift" scenario complete'.
- Tracker on entry: 'Telogrus Rift / New Stage / Speak with Umbric.' and 'Stage 1 / Telogrus Rift / 0/1 Speak with Umbric.'.
- Umbric gossip shows 'We've been working for years...' (npc_text 32740) + 'What is this place?' (option 136659). Selecting it -> 'A Walk in Shadow / New Stage / Walk with Umbric and Alleria.' tracker 'Stage 2', and chat lines
  06:36 Alleria 'There, up ahead. That must be Umbric.' / 06:37 Alleria 'Magister Umbric! I am Alleria Windrunner.' / Umbric 'Alleria Windrunner!? How did... My, what an unexpected honor!' / 'My people and I heard tales of what transpired on Argus...'
  Server log: `instance_telogrus_rift: scenario step 0 (id 3519) completed`.
## NOT done / open
- A REAL right-click on the rift at the spire did not cast 250798 (the `.telogrus enter` hook did, with identical effect). Right-click on Umbric worked. Suspect the spellclick path for creature 130877 (npcflag 0 in creature_template -
  LoadNPCSpellClickSpells should add the flag; check `npc_spellclick_spells` row conditions/user_type, range, unit_flags 768 / unit_flags2 67110912 (NOT_SELECTABLE? 768 = 0x300 = IMMUNE_TO_PC|IMMUNE_TO_NPC), or the phase of the creature vs the player).
  Run 3: debug with TC_LOG on Unit::HandleSpellClick (and `.npc info` on the rift) before anything else.
- Alleria accept line 142599 on accepting 48962 was not observed (quest was added with `.quest add`, which skips the NPC's SmartAI accept event; needs a real quest-giver accept).
- Stage 3 flow, the cube identity (409025 'Void Storage Cube' is only a name match), the void-wave visual, Alleria fighting alongside, the walk-past-the-player animation fidelity, 'Look out!' yell.
- Steps 3-9 (plan from docs/reference/void-elf-telogrus-timeline.md in the root repo): see the Next list of run 1 items 4 and 6; stage times 3662 10:26, 3673 11:22, 3495 11:54, 3496 12:07, 3520 12:42, 3674 13:06.
## Test recipe
`./stack.sh up telogrus529`, `./client.sh telogrus529 launch --no-harness`; set Chana (guid 1) via DB offline: map 530 at 7829.5,-7910.8,309, level 60, character_queststatus_rewarded 49787; client `type .quest add 48962` + `key Return`
(`type` opens the chat box itself; an extra `key Return` before it closes it); `observe telogrus529 console 'telogrus enter Chana'`; `type .go xyz 1372.86 2895.5 57.5 1622`; right-click Umbric's body (not his unit frame); option at (100,256).
Slice-only config lines: Logger.scripts.telogrus=3 and Logger.spells=3 in stacks/active/telogrus529/configs/worldserver.conf.

---
# Run 3
## Rift right-click ROOT CAUSE + fix
CMSG_SPELL_CLICK never reached the server (new DEBUG logger `spells.click` in WorldSession::HandleSpellClick / Unit::HandleSpellClick showed nothing for Chana): creature_template 130877 had npcflag 0 and
`ObjectMgr::LoadNPCSpellClickSpells` only REMOVES UNIT_NPC_FLAG_SPELLCLICK (16777216) when there is no spellclick row, it never adds it, so the client did not treat the rift as clickable
(Mole Machine 143567 has the flag in data). Fix = data only: `UPDATE creature_template SET npcflag = npcflag | 16777216 WHERE entry = 130877` (migration 05). Proof (real right-click in the client):
```
CMSG_SPELL_CLICK from Chana on Creature-0-1-530-0-130877-000000008C -> 130877
Spell::EffectTeleportToLfgDungeon: Chana -> LFGDungeons 1616 (map 1622, difficulty 12)
HandleSpellClick 130877 spell 250798: handled true
instance_telogrus_rift: player Chana entered map 1622 instance 1 difficulty 12 scenario yes
```
The debug log lines stay in the tree (DEBUG level, silent by default; enable with Logger.spells.click=2).
## Alleria accept line (real accept)
Client chat: `06:44 High Elf Ranger says: We are ready to proceed. Stay on your guard, Chana. We do not know what we might find inside.` (142599). Speaker name is the follower's template name 'High Elf Ranger' (130919) - retail shows Alleria; fix by a creature_text on a renamed/other entry or the template name (not done).
Before accepting, the black rift disc is hidden (phase 10150 only matches 49787 complete/rewarded-with-48962...); after the real accept it appears: phase OR-condition proven end to end.
## Stage 3 end to end (client, driven by GM teleports for the walk)
Gossip -> stage 2 (Alleria/Umbric conversation) -> escort to p3 + conversation end -> `stage 3 started`: tracker 'Revelations / New Stage / Use the void portal.', chat 'Alleria Windrunner yells: Look out!' in RED (line 15189 ChatType 1 renders as a yell),
then Durzaan 141052, Alleria 141053, Durzaan 141057, 142672, 141054.. (the chain). Hostiles (2x Transmogrifier 126493, Phaseblade 126491) are summoned with faction 14 (template faction is 35 = friendly) and Alleria assists
(AlleriaAssist: faction 1733 + AttackStart on the nearest Netherguard within 30 yd) - combat itself was NOT observed this run (player stood 25+ yd away).
Cube: NOT pinned. GameObjects.db2 yields nothing for map 1622 (the scenery cube is probably an ADT doodad/client object); GO 409025 'Void Storage Cube' remains an unverified placeholder that is spawned/despawned. No void-wave visual yet.
## Stage 4 (The Void) built
`UsePortal` (go_telogrus_void_rift): stage 3 portal -> completes step 2, teleports player+NPCs to (1576.97, 3035.245), spawns 6 hostiles (alternating Transmogrifier 126493 / Adept 126492, faction 14) at RepelWave points along the Zygor path to (1660.48,3079.74);
`npc_telogrus_netherguard` (126491/2/3) barks via creature_text (126493 130987 'The Dark Ones demand your end.', 126492 130997 'I serve the end of all things.') on engage 1/3 and reports deaths (SetData 200);
6 kills -> Complete(step 3) + void portal 2 at (1738.06, 3123.80); portal 2 -> Complete(step 4) + teleport to (1870.373, 3310.70).
Client proof (portal via `.telogrus use Chana`): tracker 'Stage 4 / The Void / Repel the void. 0%' with three red hostile nameplates (f3-stage4.png). Kill-to-step-3 and portal 2 are NOT yet exercised.
## Remaining plan
- Stage 4: the objective is a PROGRESS BAR (criteria 60700 asset/amount - read Criteria/CriteriaTree for 'Void repelled'); feed per-kill progress instead of only force-completing; 'Over here!' = BroadcastText 135513 (Alleria, sound 87490, next to 135512) at ~9:53 in stage 3.
- Real portal click on the first portal (only the debug hook was used for stage 3 -> 4); Alleria/Umbric movement along the path with the player (escort waits for player within 22 yd; GM teleports were used).
- Stage 5 portal 2 -> stage 6 (3495 'A Force Approaches', criteria 60719 'Close the rift': kill Dark Manifestation 126559 waves at (1870.37,3310.70)), stage 7 Nhr'ghesh 126589 (3496), portal 3 (1900.63,3311.37), stage 9 voidforges (3 GOs at (2056.2,3308.9) (2146.9,3320.3) (2105.9,3371.0), criteria 60802),
  stage 10 Durzaan 126470 at (2111.4,3333.4) + combat lines (142659 142660 142666-142670 chains: find ConversationLine by BroadcastTextID), exit rift GO 279607 (2105.3,3332.3), post-fight Umbric lines 141066/143610/143612/143614/143615 and Alleria/Anduin pledge.
- Feed quest 48962's objective (criteria tree 61129 '"Telogrus Rift" scenario complete') on scenario completion; leave via the exit rift (entry point is set by the effect).
- Netherguard Phaseblade 126491 has no barks wired. Release the debug hooks (`.telogrus ...`) or keep as GM-only.

---
# Run 4 - playable end to end (every step completes; combat/portal/forge clicks driven by GM test hooks, see Stand-ins)
Commits: see git log (stage flow commit + this one). All stages ran in the client on Chana: real rift click -> gossip -> meeting conversation -> stage 3 'Revelations' -> portal -> 4 'The Void' -> portal 2 -> 6 'A Force Approaches' -> 7 Nhr'ghesh -> portal 3 -> forges -> Durzaan -> ending -> exit -> Aysa turn-in.
Server log (all 10 steps): `scenario step 0 (id 3519) completed` ... `step 3 (id 3662)`, `step 4 (id 3673)`, `step 5 (id 3495)`, `step 6 (id 3496)`, `step 7 (id 3520)`, `step 8 (id 3674)`, `step 9 (id 3491) completed`, `Durzaan defeated, scenario complete, exit rift open`.
Quest: after completion character_queststatus 48962 status 1 (tracker 'Speak with Aysa Cloudsinger in Stormwind to hear the end of this tale.'); real turn-in at Aysa 126332 in the Stormwind Embassy -> character_queststatus_rewarded 48962 AND character_achievement 12242 ('Allied Races: Void Elf', criteria type 27 CompleteQuest 48962) present.
## What was built (TelogrusRift.cpp)
- Stage machine `_stage` (= scenario OrderIndex). Progress steps are fed through the type-92 criteria assets (59981 x5 per kill = 30 units for tree 60700; 60000 x1 per Dark Manifestation, 12; 60002; 60173 x1 per forge; 59982) so the client bar fills (tracker showed 100%), BUT the server does not complete the step by itself - each step is also force-completed (`Complete(step)`) once the kill/forge threshold is met.
- 4: 6 Netherguard (Transmogrifier/Adept) on the Zygor path; 6 kills -> step 3 done, portal 2 open + conversation 905294 (141059/141060/142688). 5: portal 2 -> teleport to (1870.37,3310.7) + conversation 905295 (141061, 141062). 6: waves of 4 Dark Manifestations (126559) until 12 died. 7: Nhr'ghesh 126589 (conv 905296 142659 at spawn).
  portal 3 at (1900.63,3311.37) + conv 905297 (142660, 142689). 8/9: three forge stand-ins (GO 415220 goobers at the Zygor voidforge coordinates) -> conv 905298 at arrival, 905299 at the 2nd forge; 3rd forge -> Durzaan (the same 126470 that voiced the chains) teleports to (2111.4,3333.4), hostile, health = 4x player max;
  engage -> conv 905300 (142691/142692). Death -> Complete(step 9), ending conv 905303 (141066.. 143614), exit stand-in GO 415223 at (2105.33,3332.28) -> Stormwind (-8148, 822, 75.8) next to Aysa; quest objective fed with player->UpdateCriteria(CompleteScenario,1410).
  Hostile creatures: faction 14 set at summon, health scaled to the player's max health (0.25-0.3x for trash, 2.5x Nhr'ghesh, 4x Durzaan). Alleria assists (faction 1733 + AttackStart on the nearest hostile within 30 yd).
- Conversation ids 905294-905303 (905302 unused) with ConversationLine heads 14253, 14255, 15162, 15164, 15166, 15168, 15172, 15174, 15177; ScriptName conversation_telogrus_plain; actor idx by text/sound: male text + Durzaan/Umbric lists in the migration generator (Umbric 141066/143610/143612/143614/143615).
- Speaker name: 130919's template name was 'High Elf Ranger'; renamed to 'Alleria Windrunner' (migration 05). Client shows `07:07 Alleria Windrunner says: We are ready to proceed. Stay on your guard, Chana...` after a real accept. Follower/accept/turn-in unaffected (entry unchanged). (126321 per Zygor not used.)
- 'Over here!' 135513 (Alleria creature_text 126602 group 0) 36 s after stage 3 starts: seen in chat ('Alleria Windrunner says: Over here!').
## Stand-ins / not retail-exact (TODO)
- Combat clicks: kills were done with the GM hook `.telogrus kill <player>` (kills hostile faction-14 mobs near the player), portal and forge clicks with `.telogrus use <player>` (nearest rift/forge/exit GO), GM `.go xyz` for the walk. REAL combat was attempted with Tab+abilities but a lvl-60 DK key spam did not engage; Alleria assist in real combat is still unobserved.
  A real GO click on the void portal GO 415210 / forge 415220 / exit 415223 was not tried; they are type-10 goobers with ScriptName go_telogrus_void_rift (no gossip menu): confirm they are clickable (flags) before calling the path done.
- Voidforge GO and exit rift are goober stand-ins (415220/415223, displayId 42710 = the void rift model): no 'Voidforge' gameobject template exists; real exit 'Rift to Stormwind' 279607 (type 22, spell 258310) not used.
- Cube: still GO 409025 placeholder (no void-wave visual). Durzaan mid-fight lines 15174 (142696/142697) and the death line 14261/14262 are defined (905301) but not triggered. Phaseblade has no barks. Timeline pacing (conversation start times vs the video) not tuned; conversations start at the stage start.
- 'Dark orbs to avoid' (Zygor stage 4), Alleria/Umbric escort animation beyond teleports, and per-stage 'Over here' gating are not implemented. The scenario instance and quest after the scenario: leaving the instance by hearthing etc. is untested.
- Debug hooks `.telogrus enter|speak|use|kill|tp` remain (GM, console OK).

---
# Run 5 (playability) - PARTIAL (50-minute cap; items 1 and 2 coded but only partly proven)
## 3. Combat - root cause of run 4's 'Tab+keys did not engage'
It was the CHAT BOX, not the data: after `type .go ...` + `key Return` the chat edit box stayed open ('Say:' visible), so Tab/1-5 went into chat. With `key Escape` (box closed) before `key Tab`/`key 1..5`
the real combat works: hostiles show RED nameplates (Netherguard Transmogrifier / Phaseblade / Adept), Tab targets them, they attack (13k hits on a lvl-90 DK), the target frame shows 'Level 89' (scaled to the player), Chana's
abilities fire, and the first stage-3 fight killed enough to give XP (level 60->90, 'XP 42,953,519' floating text; the template levels/ContentTuning scale to the player, so they hit very hard - tune HP/damage in run 6).
Faction 14 set by the script is fine; no unit_flags/immune bits on 126491/2/3 (0). Recipe: client .test files r5d/r5e/r5f/r5l/r5m/r5n (`key Escape` first!).
Still unobserved: Alleria assisting (she was out of view), a stage-4 kill-to-step with real kills (the hostiles are level 89 with 0.3x player max HP; the key spam did not finish one in ~25 s).
Arrival z note: stage 4 hostiles stand at z 26-31 (terrain grid) - `.go` into that area must use z ~27, not 60 (player would fall).
## 4. Real clicks
- Spire rift (spellclick 130877): real right-click works (CMSG_SPELL_CLICK -> entered map 1622).
- Umbric gossip: real click works.
- Void portal 1 (GO 415210): a REAL right-click on the small dark disc beside Durzaan at (1387.25,2864.59) completed step 2 (`scenario step 2 (id 3490) completed`) - no hook. NB the click must land on the small disc (the big dark disc in the sky is client scenery).
  The player must stand within ~5 yd. Portals 2/3, forges, exit: NOT yet clicked for real (same template, Data0 lock 0, no GO flags, so expected to behave the same).
## 2. Criteria completion - findings
Data: step trees are ProgressBar (op 9, amount 30 / 12) over a child (amount 1 weight) with criteria type 92 (asset = GameEvent id), CompleteAll (op 4) wrappers for the portal steps, and `Scenario::CanCompleteCriteriaTree` requires the step to be the CURRENT step.
`CriteriaHandler::IsCompletedCriteriaTree` supports ProgressBar, so the feed path (`UpdateCriteria(AnyoneTriggerGameEventScenario, asset)`) should complete the step by itself; run 4 force-completed anyway. This run replaced the force with `CompleteFed(step)`:
after the Feed it logs `step N COMPLETED BY CRITERIA` if the server advanced the step, else `NOT completed by criteria, forcing` and falls back to Complete(). Not exercised (no real stage-4 kill finished) - grep those two strings in the next run.
Suspect to check: `IsGameMaster()` / RBAC_PERM_CANNOT_EARN_ACHIEVEMENTS early-returns in `CriteriaHandler::UpdateCriteria` (a GM-on tester gets bar progress packets from nowhere else, so run `.gm off`: done in r5a.test).
## 1. Per-viewer Alleria (coded, build ok, NOT proven in the client)
- Migration (end of file): 130919 name reverted to 'High Elf Ranger', its creature_text/smart id 4 removed; new template 905289 'Alleria Windrunner' (copy of 130919 incl. model/difficulty/addon/AI rows, quest starter 48962, ender 49787, accept line 142599 smart id 4 + creature_text).
- C++ `zone_ghostlands.cpp` conversation 6636 (`conversation_dawnspair_spire_to_ghostlands::OnCreate`): the owner-only SmoothPhasing clone is now summoned as NPC_ALLERIA_PERSONAL 905289 (Map::SummonCreature with private owner) instead of SummonPersonalClone(130919); conversation 6471 looks the clone up by 905289.
- Not tested: the 6636 conversation (Ghostlands intro) was not replayed this run, so the clone/name, the accept line from the clone, and the 49787 turn-in through the clone are UNVERIFIED. Relog case: the clone does not exist after relog, so the owner sees 'High Elf Ranger' (matches retail's brief relog window but does not self-correct - needs a login re-summon).
## 5. Full pass - hooks still needed
Walking (escort legs: `.go xyz` - no real key-hold movement tried), portals 2/3 + forges + exit clicks (unproved), kill-to-step for stages 4-10 (key spam too weak; use a stronger char or lower hostile HP).
## Run 6 list
Verify per-viewer Alleria (replay 6636, accept 48962 from the clone, turn-in), real kills -> `COMPLETED BY CRITERIA` log, real clicks on portals 2/3/forges/exit, Alleria assist, hostile HP/damage tuning, cube void wave, real Voidforge/exit 279607, stage-4 dark orbs, Durzaan 905301 mid-fight conversation, timeline timing.

---
# Run 6 (PARTIAL - 50-minute cap)
## 1. Alleria per-viewer = retail 126321 - DONE and proven in the client
- Migration: 130919 name back to 'High Elf Ranger'; run-5 template 905289 and its rows dropped; 126321 (AIName SmartAI) gets creature_queststarter 48962, creature_questender 49787, smart id 0 (event 19 accept 48962 -> say) and creature_text group 0 = BroadcastText 142599 / sound 94968.
- C++ zone_ghostlands.cpp: conversation 6636 summons the owner-only SmoothPhasing clone as 126321 (NPC_ALLERIA_PERSONAL); 6471 finds it by 126321; new `player_ghostlands_alleria_relog` PlayerScript: 3 s after login, if the player is within 60 yd of the spire (map 530) with 49787 rewarded/complete or 48962 incomplete (and 48962 not rewarded) and has no clone, it re-summons it (replacing the shared 130919 for the owner via SmoothPhasingInfo).
- Client proof: relog -> `ghostlands: relog Alleria clone for Chana (ranger found)`; the owner's nameplate/target frame/gossip frame say 'Alleria Windrunner' with 'Telogrus Rift' (!) and 'The Ghostlands' entries (r6e/r6f/r6g screenshots); Accept -> chat `07:44 Alleria Windrunner says: We are ready to proceed. Stay on your guard, Chana. We do not know what we might find inside.` (r6h). NOT proven: 49787 TURN-IN (the test char's 49787 was `.quest complete`d but its objective stayed 0/1, so the turn-in stayed grey) and the 'other player sees High Elf Ranger' side (single-client slice).
## 2. Scaling - USER CORRECTION: no difficulty-12 rows
The scenario NPCs scale to the PLAYER's level like retail (all level-110 in the 2017 video). Difficulty 12 falls back to the difficulty-1 row (ContentTuning 293), so hostiles come out at player level -1 (59 vs Chana 60; 89 vs 90). I briefly added explicit difficulty-12 rows (commit "Alleria 126321 ...") and REMOVED them again (migration now only DELETEs them; commit "drop explicit difficulty-12 rows"). Hand-tuned HP (SummonHostile healthFactor, StartBoss 4x) was removed in the same run: mobs/Durzaan now use their natural scaled HP.
Run-5 failure explained: kill XP took Chana 60 -> 90 in level-60 gear. This run used `.character level 60` (gear-appropriate) with `.gm off`.
## 3. Real kills - NOT achieved yet
Real stage-4 fights run (r7f/r7g/r7h): hostile level 59, red nameplates, they hit Chana (800-1000 per hit with 300k hp via `.modify hp`), health bars go down (Adept ~60%, Transmogrifier ~85% after ~2 min of key spam), but key-spam DPS (a blind rotation of keys 1-7, Tab retargeting every 14 keys, mobs not in melee/facing) is too low to finish 6 mobs inside the cap. So `COMPLETED BY CRITERIA` vs `forcing` is still UNKNOWN; CompleteFed (run 5) is still the fallback and nothing was deleted. Next run: stronger character (several GM-added level-60 weapons / use a bot as the DPS), or a real tank/DPS rotation macro, stay in melee, keep the target (no Tab spam) - or kill with a second bot.
Stage 3 hostiles (z 63 on the ridge) do not aggro a player standing at the portal (they are optional: step 2 is just the portal).
## 4. Real clicks
Spire rift, Umbric gossip and portal 1 (again, r7e/r7f: `scenario step 2 (id 3490) completed` after a right-click at the disc ~ (640,322) when standing at (1382,2860.5) facing 0.67). Portals 2/3, forges, exit: not reached.
## 5. Real walking
Both-mouse-buttons run (`button left press` + `button right press`, `sleep N`, release) moves the character for real (run 6 first attempt ran Chana off the edge of the platform and killed her - the facing was not controlled). Needs: `.go xyz X Y Z MAP ORIENTATION` (the 5th arg sets facing) to place her facing the leg, then hold both buttons for distance/speed seconds. Not used for a completed leg.
## Client-test gotchas (this cost ~15 minutes)
- `type` opens the chat box itself; after `key Return` the box can stay open ('Say:'), and `key Escape` with nothing open opens the GAME MENU (and the next keys hit its buttons/hotkeys: 'y' opened the Achievements window). Safe pattern: `type .cmd`, `key Return`, `key Escape`; never an extra `key Return` before `type`; check the shot.
- Dead + `.go` fails ('You can't chat when you're dead'): click Release Spirit first (returns to the nearest GY, Westfall here) then `.revive` + `.go xyz`.
- The escort advances a leg only when the player is within 22 yd of Umbric: jump to ~12 yd behind him each leg, sleep ~12 s per leg.
## Left for run 7
Real kills through stages 4/6/7/10 with a strong character; `COMPLETED BY CRITERIA` check and removal of CompleteFed fallbacks; real clicks portals 2/3 + forges + exit; Alleria assisting in view; one real walking leg; 49787 turn-in through the 126321 clone with a truly completed quest; then the polish list (cube void wave, real Voidforge/exit 279607, dark orbs, Durzaan 905301, timing vs the retail timeline).

---
# Run 7 (PARTIAL)
## ROOT CAUSE: scenario steps never completed from criteria (runs 4-6 force-completed)
`CriteriaHandler::IsCompletedCriteria` (CriteriaHandler.cpp, the switch ending `default: break; return false`) had no case for `CriteriaType::AnyoneTriggerGameEventScenario` (92, what every Telogrus step criterion is) nor `PlayerTriggerGameEvent`.
The update loop in `UpdateCriteria` evaluates the CHILD tree (60701 'Void repelled', op Complete, amount 1) via IsCompletedCriteria -> always false -> `Scenario::CompletedCriteriaTree` (which then checks the ProgressBar root) was never reached, although the progress packets filled the client bar.
Fix (core, 2 case labels): `case AnyoneTriggerGameEventScenario / PlayerTriggerGameEvent: return progress->Counter >= requiredAmount;`. It is not GM-mode related (the GM early-return is a separate guard; the test ran with `.gm off`).
Proof (Chana, hook kills `.telogrus kill`, fresh instance, all via the real feed):
```
fed event 59981 x5 (x6) ... current step now 4 / step 3 COMPLETED BY CRITERIA (current step now 4)
fed event 60000 x1 (x12) ... step 5 COMPLETED BY CRITERIA (current step now 6)
fed event 60002 x1 ... step 6 COMPLETED BY CRITERIA (current step now 7)
fed event 60173 x1 (x3) ... step 8 COMPLETED BY CRITERIA (current step now 9)
```
Before the fix the same pass logged `step 3/5/6/8 NOT completed by criteria, forcing`.
Per step: 3 repel / 5 close rift / 6 Nhr'ghesh / 8 forges = CRITERIA (force fallback removed from `CompleteFed`: a miss is now an ERROR log, no force). Steps 0,1,2,4,7 (speak / walk / the three portals) are still completed by script `Complete(step)`: their criteria (60584 etc.) are game events nobody fires in the script - they could be fed via the same Feed(); 0/1 are scripted retail beats (gossip, end of conversation) - fine to keep. Step 9 (Durzaan) = `Feed(EVT_DURZAAN)` + CompleteFed in Finish(): NOT exercised this run (kill hook found 0 targets at the boss).
The `Scenario::CompleteStep: ... could not determine new step` ERROR lines still appear for steps completed by SetStepState+CompleteStep (3519,3675,3490,3520,3674): harmless (the next step starts), cause not investigated.
## Bot as killer - findings (A)
Havoctest (the only level-60 bot; pool made single via slice configs/bots.d/bots.conf: AutoLogin Min/Max 0 + Bot.Test.CharacterName=Havoctest) entered via `.telogrus enter`, its rotation fights hostiles that AGGRO it (cast verification lines in Bots.log: spell 188499 landed on 'Netherguard Transmogrifier' hp 472766 -> 437590) but it does not attack by itself (22 yd from the spawn = no aggro; had to be teleported next to them), and its guide-route goal pulls it out of the escort range, its hp ~21k vs mobs with ~470k hp: one Transmogrifier kill in ~7 min, then it died / left the instance. Level-59 Transmogrifier HP 472k (HealthModifier 4) is the retail-style scaled number; a real geared player is expected. Real bot kills fed `fed event 59981 x5` once (the first stage-4 kill) - the criteria feed from a real kill works.
Slice conf is reverted? NO - slice-only change (stacks/active/telogrus529/configs/bots.d/bots.conf, not in the tree/commit).
## Not done (client B): real clicks portals 2/3, forges, exit; walking leg; 49787 turn-in; Alleria assist; polish list. Hook `telogrus kill` now kills every non-1733 creature of the scenario entries within 300 yd (faction filter dropped: evading mobs lose faction 14).

---
# Run 8 (rebase + criteria-only steps + real clicks end to end)
## Rebase
slice/telogrus529 rebased onto the new bots (5e5fd10ace) with `git rebase --onto bots d6f5d48624` (d6f5d48624 = old bots tip = parent of 70ffe58fd4). `wow-sql-migration check` verdict ok. Build + run ok.
## Commits (order)
1. 5ca6c82c36 `Core/Criteria: handle AnyoneTriggerGameEventScenario and PlayerTriggerGameEvent in CriteriaHandler::IsCompletedCriteria` - ONLY CriteriaHandler.cpp (+2 case labels), the upstream bug (origin/master has the same gap), to be proposed upstream separately.
2. Scenario.cpp: `Core/Scenarios: only log 'could not determine new step' when there really is no new step` - the ERROR was NOT our SetStepState/CompleteStep misuse: upstream Scenario::CompleteStep logs it in the `else` of `if (IsComplete())`, i.e. after EVERY non-final step, also for steps completed by the criteria engine path. Now `else if (!newStep)`. (separate core commit)
3. Telogrus commits (script): steps 0,1,2,4,7 now feed their game-event criteria; Complete() helper removed.
## Per-step completion source (server log, all from one fresh run)
step 0 speak (crit 37328 evt 60172) CRITERIA; 1 walk (37282 evt 59980) CRITERIA; 2/4/7 portals (38503/60584, 38971/60587, 38972/60588) CRITERIA via Feed() from the portal use;
3 repel (59981 x5 per kill) CRITERIA; 5 rift (60000) CRITERIA; 6 Nhr'ghesh (60002) CRITERIA; 8 forges (60173 x3) CRITERIA; 9 Durzaan (59982) CRITERIA ('step 9 COMPLETED BY CRITERIA (current step now -1)', then 'Durzaan defeated, scenario complete, exit rift open').
No script completes left; the script only decides WHEN to feed.
## FORGE/EXIT CLICK ROOT CAUSE
Real right-clicks on GO 415220 (forge) and 415223 (exit) never reached the script (no log, no despawn) although the hook `.telogrus use` did; the same template data as 415210 except Data10 (spell 451864/451862 vs 451861) - clients do not treat them as usable. Fix: forges and the exit rift are spawned with the GO_VOID_RIFT (415210) template (known clickable) and UseObject dispatches on `_stage`/`_finished` instead of the entry. Proven: three real forge clicks -> `fed event 60173` x3 -> step 8 by criteria; real exit click -> Stormwind.
## Real vs hook this run (Chana lvl 60 `.gm off`, 300k hp)
REAL: rift at the spire (CMSG_SPELL_CLICK), Umbric gossip, real walking leg (both mouse buttons, Umbric escort 'reached path point 0..2' follows), portals 1/2/3 right-clicks, forges 1/2/3 right-clicks, exit rift right-click, Aysa 126332 right-click + 'Complete Quest' -> `character_queststatus_rewarded 48962` AND `character_achievement 12242` (Allied Races: Void Elf).
HOOK (`.telogrus kill Chana`, DPS of a blind key-spam on level-59 mobs with 472k hp / Durzaan 2.83M hp 'level 90' is impractical): stage 4 kills, stage 6 Dark Manifestations, Nhr'ghesh, Durzaan. `.go xyz` only to stand beside objects (z from `.telogrus tp <p> x y -20000` = terrain height; z 40 at portal 3 dropped Chana into the void, ground z there is 95.3).
Alleria assist in view: stage 4 screenshot r8-s4/r8-fight2 (client-evidence 20261014-1352*) shows Alleria and Umbric beside the player with hostile nameplates; Alleria's attack itself not caught on a frame. Durzaan: `Tab` found no target at the forge (r8-boss1 'There is nothing to attack') although he spoke the fight chain and was killed by the hook; he stands on a ledge above - the 'attackable at the forge' item is UNPROVEN in the client (server side: faction 14, immune flags cleared, AttackStart on the player; log 'stage 10: ... hp 2829641 level 90').
## NOT done
- 49787 genuinely completed: it needs the three 'Umbric's Notes' gameobjects (278922 at 7508.36,-6393.02,15.43 / 278923 at 7057.41,-6829.96,45.56 / 280641 at 7833.65,-7911.33,309.38, objective type 2) clicked, with Mana Shifter/Arcane Devourer mobs around the first one; the area-trigger conversations play when `.go` stands in them (7517.83,-6384.98 / 7046.62,-6828.12 / 7830.17,-7911.67 / 7860.08,-7911.7). The turn-in through the 126321 clone was not redone (run-8 test chars had `.quest complete/reward 49787` via GM).
- Polish list unchanged: cube void wave, real Voidforge/exit 279607, stage-4 dark orbs, Durzaan mid-fight 905301, timing vs timeline; Durzaan targetability in the client; reduce hostile hp for a geared player run.
- Client test scripts r8*.test in this directory (r8y/r8z = gossip..portal 3, r8v = forges, r8b1 = boss, r8e = exit; a world restart (dev-loop) drops the scenario instance and logs the client out: relaunch + enter-world).

## QA fix: single Alleria (item 552, slice alleria552)

Commits: restore zone_ghostlands.cpp to origin/master (97c91f1711); SQL 2026_10_15_02_world_alleria_single_follower (6b30bbd172); Core/Entities private-summon tracking (5774c85a14); Core/Quests summoner-only quest interaction (804433cc7c).

Findings
- 130919 is a plain spell/script follower (summoner = player, NOT private-owned); only the upstream conversation 6636 clone (`SummonPersonalClone`) is private-owned. After the revert there is exactly one 130919 registration per login and no 126321 exists anywhere.
- Core/Entities: `Player::_privateSummons` (GuidUnorderedSet), registered in `Map::SummonCreature` (Object.cpp, after SetPrivateObjectOwner, player owners only), unregistered in `TempSummon::RemoveFromWorld`, drained by `Player::DespawnPrivateSummons()` from `Player::RemoveFromWorld` (runs on logout and map leave). Temporary DBGPS INFO logging (removed from the committed tree) proved it on the slice (binary 242a4be4e2a3/ea4b3360be33):
  `.debug conversation 6636` -> `DBGPS register Creature-0-1-530-0-130919-000000020D`; `kick Andra` -> `DBGPS despawn 1 private summons of Andra` + `DBGPS unregister ...020D`.
  `telogrus enter Andra` (map 1622 loaded) -> clone `...020F` unregistered, then `despawn 0` (already gone when the player left).
- Core/Quests: `Player::IsQuestInteractionDeniedBySummon` used by GetQuestDialogStatus (None), CanSeeGossipOn (false), CanInteractWithQuestGiver and `HandleQuestgiverHelloOpcode`. Compiled and deployed; the "other player" client check was NOT done (single client slice).
- Step 1 evidence: 3-4 relogs (`console 'kick Andra'` + enter-world), one `DBGPS register ...130919` per login, `despawn 0` each time (no private clones), client `/tar Alleria` -> target frame 'Alleria Windrunner' (a2-print.png), tracker shows 'Telogrus Rift'.
- ACCEPT LINE 142599 speaker: NOT VERIFIED (ran out of the 50 min cap). The row is on 130919 (smart_scripts id 4 event 19 + creature_text 142599); the chat speaker name must be read on a real quest-giver accept (`.quest remove 48962`, accept from the follower). The 130919 template name is 'High Elf Ranger', so a creature_text speaker will most likely be 'High Elf Ranger' (the viewer-dependent name applies to the unit, not to the chat packet) -> if so bring the choice to the user (DB2 ConversationLine 14646 vs core chat-name change). Do NOT assume.
- Not done: step 2 turn-in via the scene clone, step 3 second character, step 5 click on the spire rift (only `telogrus enter` used). Test scripts a1-a7.test in this directory (a7 failed to get a target; the quest-giver click needs a model coordinate).
- Raw screenshots: stacks/evidence-archive-2026-10-15/docs/evidence/telogrus529/ (md5 list in RAW-WINDOWS.md).

### Follow-up run (item 552, acceptance b1..d2 tests)
Input recipe: Escape with no dialog open OPENS the Game Menu (click 'Return to Game' at 639,513); never stack Escapes. A hotkey typed without the chat box open opens panels (y/c/r...). Right-click the model at a screen position taken from a screenshot works (Alleria at ~553,380 when standing at 7843.76,-7918.11,308.2).
- Step 2 PASS: Andra, 49787 set complete by GM (+ objectives via DB), right-click Alleria -> 'The Ghostlands' turn-in window, Complete Quest -> 49787 rewarded (character_queststatus_rewarded has 49787), the follower is NOT despawned by the turn-in, the 48962 'Telogrus Rift' offer appears from the same unit, Accept -> quest accepted. The '?'/'!' markers were seen over her (b3/b5).
- ACCEPT LINE speaker: chat shows `09:41 High Elf Ranger says: We are ready to proceed. Stay on your guard, Andra. We do not know what we might find inside.` (b7-accepted.png; the overhead bubble is the same text). Speaker is 'High Elf Ranger' -> per spec NOT resolved: decision for the user (DB2 ConversationLine 14646 vs core chat-name change).
- Step 5 PASS: right-click the spire rift (no telogrus enter) -> zone text 'Telogrus Rift / New Stage / Speak with Umbric.', tracker 'Stage 1' (c5-rift-click.png); map 1622.
- Step 3 (server-side, NOT a second client; no second client/account exists in the slice): a bot (Trailbot) summoned beside Andra's follower: `DBGQ viewer Trailbot summon Creature-0-1-530-0-130919-000000008D summoner Player-1-00000004 denied=false` for Andra and `denied=true` for Trailbot (temporary log in Player::IsQuestInteractionDeniedBySummon, reverted). That helper gates GetQuestDialogStatus / CanSeeGossipOn / CanInteractWithQuestGiver / QUESTGIVER_HELLO, so None status and refused hello follow; the actual 'High Elf Ranger' name view for a second human was not seen.
- Step 4 count: temp log 10 s after login `DBGCOUNT Andra sees 1 creatures of entry 130919 within 100yd (map 530)` after a relog + .go to the spire (and 0 on map 1622).

### Run 3: accept line as Conversation (user: "Conversation from line 14646")
Migration 2026_10_15_03_world_alleria_accept_conversation.sql: conversation_template 905304 (FirstLineId 14646, ScriptName conversation_high_elf_ranger_to_ghostlands; id invented, retail's unknown), conversation_actors (905304, 61831, Idx 0), conversation_line_template 14646, SmartAI 130919 id 4 event 19 (48962) -> action 143 target invoker (SmartScript.cpp:2446 creates it with the player as creator/private owner); creature_text/old say removed.
Accept on a clean build (ce43fd4dad code): chat `09:55 Alleria Windrunner says: We are ready to proceed. Stay on your guard, Andra. We do not know what we might find inside.` (e2-accepted.png; talking bubble same text). Relog: one 'Alleria Windrunner' (e3-relog.png).
Side effect: `Attempted to start conversation (Id: 905304) multiple times.` once per accept (ERROR, harmless): SmartScript creates with autoStart=true and the upstream script's OnCreate also calls Start(). Fix later if wanted (own ConversationAI that does not Start, or autoStart false for action 143).

### Run 4: accept conversation from C++ (user: "C++ quest-accept hook")
`quest_telogrus_rift_accept` (Custom/Scenarios/TelogrusRift.cpp, registered in AddSC_instance_telogrus_rift) creates conversation 905304 with autoStart=false on oldStatus NONE -> newStatus INCOMPLETE (Player::AddQuest / SetQuestStatus only; login load does not call it). Migration 2026_10_15_04_world_telogrus_accept_quest_script.sql: DELETE smart_scripts 130919 id 4, quest_template_addon 48962 ScriptName.
Results: accept chat `10:13 Alleria Windrunner says: We are ready to proceed. Stay on your guard, Andra. We do not know what we might find inside.` once (f2-accepted.png); `observe logs --grep 'multiple times' --match count` = 0; relog: one Alleria, no replay (f3-later.png).
