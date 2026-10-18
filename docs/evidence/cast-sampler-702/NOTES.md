# item 702 - BLOCKED at preflight
C++ (commit fce89267a6) + slice conf Logger.spells.cast=3,Server done, built, deployed, worldserver up.
Andra placed via .go xyz. `tools/client-testing/cast-sampler.py slice-cast702 35395 1 --char Andra --target "Training Dummy"` -> rc=2:
cast-sample: refused: the spell is not on the main action bar (slots found: [63]); drag it to a slot 1-12 in the client - never stage it through DB rows
(without --char: refused, 4 characters online: Andra, Trailbot, Furybot, Levelbot -> --char Andra is required.)
Brief says STOP when the slot is not 1..12. No casts done; no excerpt.log.
Needs: a way to put Judgment(35395) on slots 1-12 via the client (drag/C_ActionBar PlaceAction through .wth eval is a client action) or a sampler accepting slot 63 (bar 6 / bonus bar?).

## Run 4 (2026-10-18): blocked at worldserver boot, before any client step
`./stack.sh new slice-cast702 --bots 3 --with-client --reuse` recreated the stack on e5af181168; `./dev-loop.sh --stack` built/deployed,
but the worldserver crash-loops in the characters updater:
  Applying update "2026_10_18_02_characters_bot_travel_edges.sql"
  ERROR 1146 at line 3 in /home/circleci/project/sql/custom/characters/2026_10_18_02_characters_bot_travel_edges.sql: Table 'characters.bot_travel_inn' doesn't exist
That file comes from the LIVE mount /home/accoleon/wowmidnight/local_sql_fixes/characters (mounted over sql/custom/characters),
newer than this branch (base 78b63c7fe4) and the 2026-10-14 DB template, which lack the table bot_travel_inn.
Fix needs main: either rebase slice/slice-cast702 onto a bots tip that creates bot_travel_inn (and refresh template), or remove
that file from local_sql_fixes. Slice cannot (live-surface; no DB hand-writes). Logger.spells.cast=3,Server was appended to slice conf.
No client step, no sampler run was done.

## Run 5 (2026-10-18) - boot + slot move OK, blocked at sampler preflight: dummy not visible

- `stack.sh up`, `dev-loop.sh --stack slice-cast702` rebuilt 9dbbd69473 (rev ok); worldserver booted (rebase fixed the migration). Logger line present (grep -c = 1).
- Slot move through the client worked: `.wth eval Andra PickupAction(63) PlaceAction(3) ClearCursor() return C_ActionBar.FindSpellActionButtons(35395)` -> `WTH reply req=1 ... json={"results":[[3]]}`.
- First sampler call refused `wth: secure carrier not loaded` -> `./client.sh slice-cast702 addon install --secure`, relaunch `--mods Interface`, enter-world: OK. A "What's New" popup was closed with Escape.
- Cast 1 NOT run. Sampler (3 attempts, also after a teleport away and back):
  `cast-sample: refused: the character has no target: pass --target NAME, ...` rc=2
  `.wth do Andra target Training Dummy` -> `{"action":"target","arg":"Training Dummy","exists":false,...}`; `.wth get Andra target` -> `{"exists":false}`.
  `C_NamePlate.GetNamePlates()` is empty at (-8468.5,1155.5).
- Cause lead: dummy creature guid 650994 (entry 108420) has `PhaseId=6666`; `phase_area` maps 6666 to AreaId 4411 ("Pre-Broken Shore Stormwind Harbor"), no conditions rows. Andra reports GetSubZoneText "Stormwind Harbor" but the client does not see the dummy, so the character is probably not in phase 6666 (area id at that spot is not 4411, or the spawn is not loaded). Not yet checked: `.gps`-style area id of Andra; a dummy in phase 0 near the spot (6 entry-108420 rows are within 30 yd).
- No GM phase/aura/DB shortcut tried (out of the brief's method).
