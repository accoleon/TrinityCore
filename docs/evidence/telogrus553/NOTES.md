# Item 553 - Telogrus Rift QA fixes 2,3,5,10,11,12,13 (slice tel553, branch slice/tel553)
Final acceptance run: `stage12.test` (this dir; Andra guid 4, `.gm off`; quest 48962 removed with `.quest remove`, re-accepted by a real right-click on Alleria 130919 on the Dawnstar spire, rift clicked -> real entry via spellclick 250798).
Drive helpers: `telogrus speak|tp|kill` console hooks (GM only) skip the walking/combat; entry, escort, cube scene, stage-3 conversation, portal click + cast bar + landing are real server flow.
`type` already sends Return (an extra `key Return` reopens the chat box). `.go xyz` needs `-20000` z via `telogrus tp` (ground height).

## Migrations
- world `2026_10_15_06_world_telogrus_553_entry_portals.sql`: lfg 1616 entry (fix 2), creature 127018 spellclick flags + ScriptName npc_telogrus_void_rift + npc_spellclick_spells (259544 instant dummy, cast_flags 3) (fix 11/12), conversation_actors idx 2 = Durzaan talking head (CreatureId 126470, display 79003) for 905293-905301 (fix 10).
- hotfixes `2026_10_15_01_hotfixes_telogrus_553_teleport_spell.sql`: spell 1325707 'Teleport': spell_name, spell_misc id 9325707 (CastingTimeIndex 16 = 1500 ms, range 1, icon 135736), spell_effect id 9325707 (DUMMY, target caster), **hotfix_blob for the Spell table (hash 0xE111669E)** and hotfix_data Id 1325708 for all 4 tables (name 0x46C66698, Spell 0xE111669E, misc 0xC603EE28, effect 0xF04238A5).
  LESSON: without the Spell blob row the client treated 1325707 as unknown: server sent SMSG_SPELL_START but no cast bar. Delete client `Cache/ADB/enUS/DBCache.bin*` when re-testing hotfix changes.
- LESSON 2: the client draws no cast bar for the spell the spellclick itself casts. So the spellclick spell is the existing instant dummy 259544 and `npc_telogrus_void_rift::OnSpellClick` makes the clicker cast 1325707 normally; `spell_telogrus_teleport` (OnEffectHit, DUMMY) calls `UseObject(player, nearest 127018)` when the 1.5 s cast completes (log `cast finished`, 1.6 s after the click).

## Code (src/server/scripts/Custom/Scenarios/TelogrusRift.cpp)
- Fix 2: OnPlayerEnter summons Alleria 2 yd to the player's left; EVENT_ALLERIA_TO_UMBRIC walks her to (1375.364, 2889.952).
- Fix 3: SpawnCube (at the gossip) = Puzzle Box 126354 at CubePos + two Void Mage 126630 3 yd either side; at the cube arrival StartCubeBeams (Umbric points + faces the box, mages cast 259307 'Alleria Rift Beam' non-triggered = real channel, `channeling 1` in the log), stage 3 starts 8 s later (EVENT_CUBE_DONE) and the box + mages despawn. LIMITATION: 259307's visual is a vertical beam on the box (a blue column to the sky), not a mage-to-box ray; 259308 (Arcane) is the same shape; 150905 'Void Beam' is a thin dark ray. If the user wants side beams, look for a spell with a SpellVisualKit beam attachment (not found in 10 min).
- Fix 5: each leg Alleria targets goal + 2.5 yd to Umbric's left (perpendicular of start->goal heading), same walk speed trimmed by the path-length ratio (0.8..1.25); log `escort leg N ... apart X yd`: 2.30-2.50 yd on the last leg (was 3.9 without the ratio).
- Fix 10: TryStage3 no longer summons 126470; conversation actors idx 2 come from conversation_actors (talking head). StartBoss still summons him.
- Fix 11: SpawnPortal summons creature 127018 (every portal/forge/exit); UseObject takes a Creature; GO 415210 AI is a no-op; `.telogrus use` finds the nearest 127018.
- Fix 13: Portal1Dest (1530.52, 2981.64, z 16.4996, o 0.778456); Teleport(player, dest, z, o). Log `teleport Andra to 1530.52,2981.64,16.4996 o 0.778456`; `.gps` in the client shows X 1530.520020 Y 2981.639893 Z 16.499599 Orientation 0.778456.

## Evidence (raw PNGs archived, see RAW-WINDOWS.md; final run 20261015-1856..1858)
2 entry: 02-entry-alleria / 02-entry-gps (`.gps` X 1381.51 Y 2873.42, Alleria beside). 3: 03-cube-beams(-b,-c). 5: 05-walk-a/b/c + the `escort leg` log lines. 10: 10-stage3-talking-head (no Durzaan model; 'Nether-Prince Durzaan says' lines via talking head). 11: 11-portal-tooltip ('Void Rift / Telogrus Rift'; the client tooltip does not print 'NPC ID' without a debug addon, the creature entry 127018 is in `CMSG_SPELL_CLICK ... -> 127018` and the summon log). 12: 12-teleport-cast-a (bar 'Teleport'). 13: 13-landing-gps. Scenario step 'Stage 3' -> 'Stage 4 The Void' after the portal (earlier run showed 'Stage 4 / Repel the void. 0%').
Server.log: 0 ERROR lines matching telogrus|Conversation|1325707|spell_telogrus (grep -cE '^ERROR.*(telogrus|onversation|1325707)' = 0).

## Left / not done
- Beam shape (above). The debug INFO lines (`escort leg`, cast start/finished, teleport) are noisy in Server.log; remove or demote before promote if wanted.
- Out of scope per brief: 4, 6, 7/8/14, 9.
- Slice-only config: Logger.scripts.telogrus=3, Logger.spells=2, Logger.spells.click=2 in stacks/active/tel553/configs/worldserver.conf (not committed).
