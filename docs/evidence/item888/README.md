# item888 - stefalwow Mardum port (slice-888)

Targeted port of stefalwow 561180f3bb's Mardum work onto `bots` (base e8a6e77137), with the brief's defect
fixes, plus the bot client paths it needs. Acceptance: `observe slice-888 check docs/evidence/item888/acceptance.check`
-> `acceptance.check.out`. Raw windows: `RAW-WINDOWS.md`.

## What was ported, and how

| piece | where | note |
|---|---|---|
| 22 creature AIs, 6 GO AIs, 3 player scripts, 1 quest script, 1 spell script, 2 AT AIs | `zone_mardum.cpp`, namespace `Scripts::BrokenIsles::Mardum` | generated from stefalwow's 8 files by `gen_port.py` + `apply_zm.py` (each change from the source is a `Port fix:` comment). Ours kept: Beliash (tap-list credit), Cyana Fel Hammer, Fel Secrets. Not ported: scene 1116 and the 40077 talk (item 877). |
| world data | `2026_10_31_01_world_mardum_stefalwow_port.sql` | the row delta of stefalwow's 5 SQL files against this tip (`delta.py`), filtered by `filter.sql`, emitted by `emit.py`; VerifiedBuild-only differences skipped |
| boot fix-ups | `_02_..._fixups.sql` | spreader spawn-tracking phase, conversation 735 actor, vehicle accessories, unit_flags3, 40077 loot, two generic bunnies |
| phase 5077 | `_03_..._phase_5077_cryptic_hollow.sql` | see "Phases" |
| Fel Geyser target | `_04_..._prolifica_fel_geyser_target.sql` | 197217 had no implicit-target condition; its periodic dest-dest trigger on a player's summon segfaulted the worldserver (core 620480: `Spell::SelectImplicitDestDestTargets` -> `WorldObject::MovePositionToFirstCollision`) |
| 100543 spellclick | `_05_..._wounded_demon_hunter_spellclick.sql` | npcflag 0 although its spellclick row exists (siblings 100545/100549 carry the flag) |
| no-NPC-damage clamp | `spell_generic.cpp` | the absorb clamps at the floor; `_45` variant registered. Only other user: creature 128703 (`_70`, spell 155893) |

GUIDs: stefalwow's creature 70032949+N -> 70708000+N, 70064292+N -> 70708400+N; GO 70004527+N -> 70708000+N (its
range holds 16 upstream map-1594 GOs on this tip, which its `DELETE ... BETWEEN` would have wiped), 70012795+N ->
70708100+N. Duplicates of ours (Fel Hammer 70707264-326, Izal 70033074, tome 70707071) are not ported; ours kept.

## Defects (brief 1-11)

| # | fix | proof |
|---|---|---|
| 1 | 39663 escort runs on 4 personal clones (`SummonPersonalClone`), shared NPCs untouched; fly-off SAI rows not ported | `excerpts.txt` "39663": the same 4 shared guids at the same positions at both accepts and 45 s later; accepts 1.1 s apart (Zfwc/Zfwd) |
| 2 | banner credits every user whose quest is open; sabotage on a personal trigger clone; no NOT_SELECTABLE; one sabotage per player at a time | three bots back to back on 243968 and 243967, each with banner + devastator credit |
| 3 | `DespawnOrUnsummon(0s, 30s)` | code |
| 4 | downstairs credit while 281206 is open (and Tyranna's 278675 done); no remembered set | Xkey abandoned 38728 after the credit, retook it, credited again |
| 5 | Jace's lambda resolves the GUID | code |
| 6 | no script casts of 193387/192140; RewardSpell casts them (movie 471 plays from the reward) | `movie 471 started/complete` lines |
| 7 | KillSelf kept | Xsaca and Xsacb picked 19016 -> 19132 option 0 ("Sacrifice me"), died, resurrected, kept the script credit |
| 8 | ours (tap list) | - |
| 9 | Tyranna: shared Kayn 97244 stays, spider spawns not ported (swarm summons at their positions), Queen's Bite kept, Fel Hammer Illidari engage on her aggro (item 883) | every 38728 attempt logs the 4 engage lines; kills 16-27 s after the bot's engage; Kayn present 45 s after each death |
| 10 | phases resolved (below); no always-visible guesses | - |
| 11 | Fel Spreader not despawned for all; Prolifica tome not toggled, no forced always-visible corpse | code |

## Phases (defect 10)

Phase.db2 flags: every Mardum phase in `phase_area` is Cosmetic (0x10) except 5310/5311 (area 7741), 5084 and
5077 (Cryptic Hollow, 7754) and 102 (Fel Hammer, 7749). A player holding a non-cosmetic phase sees no phase-0
spawn. TDB bound 5077 to the whole zone 7705 under 39495 incomplete/complete/rewarded, so from 39495 on nothing
phase-0 on Mardum was visible: this is what stefalwow's "forced always visible due to missing/unknown phase ids"
list (~60 entries + 9 guids) papered over, and it also doubled the TDB 5310/5311 phase copies. All 62 phase-5077
spawns are in 7754, so migration 03 binds 5077 there and no always-visible flag is ported. 5357 ("not sure when
this starts"): its condition (40222 complete/rewarded) is already ours and matches Mannethrel's role (the
39515/39516 teacher after 40051). 101/102 (Fel Hammer) are ours. Prolifica (NPCs.cpp:1562): her spawn is phase
5344 (Kor'vas at the Imp Mother cave, 40222 not complete). No guess was taken.

## Bot client paths

- `BotReportGameObjectUse`: after each `GameObject::Use` and after a lock key-spell cast, the bot drives
  `WorldSession::HandleGameobjectReportUse` (the recorded client sends CMSG_CAST_SPELL then
  CMSG_GAME_OBJ_REPORT_USE for a locked object: `docs/evidence/364-wobj-click/EVIDENCE.md`). Line: `Bot '<n>' go <entry> report-use`.
- `BotMgr::CompleteBotMovie`: `HandleCompleteMovie` after a 10 s hold (Movie.db2 has no length). Line:
  `Bot '<n>' movie <id> complete`. The questing tick holds while a movie plays.
- A `talk` step on a creature with no spawn clicks the same-name gameobject nearest the step point (38759's
  "Jailer Cage": guide creature 103381, world goobers 242987/242989/242990/244916).
- A C++-scripted gossip NPC (no SmartAI option) gets a random option, following submenus (Sevis 99915, Ashtongue
  Mystic 99914); before, these fell to the bound-talk `KilledMonsterCredit` fallback.
- The revive-away point (item 218) searches the floor down from the corpse's height (it used MAX_HEIGHT: a
  Foul Creche revive at z 446 over a z 80 floor).

## Results (slice-888, final build 13609ec4a8 + migration 05)

`acceptance.check.out`: 36 passed, 1 failed (the unaided pair, below).

**Unaided (acceptance 1): FAIL.** Yaa and Yab (fresh DH, 40077 rewarded by GM, placed at Kayn 98229, guide step 3,
20:45:53-21:45:53 UTC) both rewarded 40378 and no further. Yab: 39049 `step_kills_bot` (died 3 times at the kill
step, killer Felguard Sentry / Inquisitor Baleful "level 45 (for this bot 8)") then `kill_no_target` (objective
96159, the Colossal Infernal Baleful summons, has no spawn). Yaa: 38759 `objective_no_credit` at 3 of 5 after 3
rewinds (deaths to Anguish Jailers / Felguard Sentries, one revive inside a lava pit at z -92). Both are item 877's
class (40077-zone combat level 45, Mardum falls/pits), not the port. Earlier pairs on earlier builds stopped on
defects this run fixed (the phase-5077 blind spot, the 38759 cage alias, the Fel Geyser crash).

**GM-staged heads (acceptance 2)** - rewarded rows: 38725 Ylegion, Ycreche (ender Kor'vas 98711); 39663 Zfwa-d;
38728 Zfwa-d, Kfwa, Kfwb, Xkey (keystone loot 124672, downstairs credit 101760); 38729 Zfwa-d, Kfwa, Lrtb, Xkey
(keystone, Fel Portal, movie 471, teleport to map 1468); 38765 Xsaca (rewarded), Xsacb (complete). Not rewarded:
38727 (banners and devastators credited for every bot; turn-in at step 41 waits on 38819), 38819 (bound group
kill 93716 / talk 100543 / talk 101947 loops: no 100543 in range of the guide point after migration 05), 40222
(the bots' navmesh path to Prolifica inside the Foul Creche runs over the volcano: Ytome climbed to z 204 and
stopped `hop_failed`; Kbana/Hetome the same, after lava deaths).

**Shared state (acceptance 3)**: three bots took the same banners 243968 and 243967 back to back, each credited
banner + devastator; at two 39663 accepts 1.1 s apart, Kayn 93127, Kor'vas 99045, Cyana 96420 and Allari 96655
(the same 4 guids) were at the same positions at both accepts and 45 s later; Kayn 97244 alive at the same spot
45 s after each Tyranna death (8 deaths logged).

**Framework lines (acceptance 4)**: report-use on banners 243965/243967/243968, keystone 245728, Fel Portal 244466,
Jailer Cages, gateway activators; `movie 471 complete` for every 38729 turn-in. Never exercised: Legion
Communicator 244439/244440 (bonus quest 39279 is swept off the log: no guide step names it) and Spire Stabilizer
245995/246012 (no guide step clicks it).

**Fallbacks** (map 1481, quests 40378-38729, all boots): bound-talk `interacted with` 2 (Unhavb 40379 Ashtongue
Mystic, Ksac 38765 Sevis - both before the C++-gossip walk; 0 since), by-entry 1 (Xkey 38729 keystone: its use
straddled the 20:45:19 restart and the re-run's 10 s script credit missed the bot's 12 s wait).

**883 (acceptance 5)**: every 38728 attempt logged the four engage lines on Tyranna's aggro; engage-to-kill
16-27 s (Gfwa 27.0, Kfwa 24.9/16.4, Xkey 15.8/17.8, Kfwb 25.9, Zfwa 17.9).

**Regression (acceptance 6)**: 26228 (Wreg): `scripted event use:57761 ... started`, `ended (vehicle_exit)`,
turned in. DBErrors first boot vs last boot: one aggregate count line (+1 GO loot reference, sample ids
unchanged), 0 lines naming a ported entry. **Duplicates (acceptance 7)**: 125 (first boot 126), 0 with a ported guid.

## Open

- Zfwb/Zfwc found no keystone at their first 38729 click (both carried phases the framework force-added for
  Tyranna, `PhaseBotInto`); a relog retry got Kayn's re-summon and the credit.
- 38819 bound group (100543 not in range of (1853,1568)); 40222 Foul Creche navmesh; the Molten Shore ->
  Shivarra gateway walk (`hop_failed`, item 877) - the 38765 heads were GM-teleported to Sevis after the accept.
- Map 1468 step 120: `no_route` for a point 15 yd from the Vault of the Wardens arrival (next guide).
