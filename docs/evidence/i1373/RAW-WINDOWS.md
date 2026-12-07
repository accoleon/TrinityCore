# Raw windows, item 1373

All under `stacks/evidence-archive-2026-12-04/docs/evidence/i1373/` unless named otherwise.

## Run 1

- `stacks/evidence-archive-2026-12-03/docs/evidence/i1373/venomous-abyss-encounters.log` (md5 230695df7cc1ee9e570553c4b2ba77df): the Server.log lines "The Venomous Abyss:" (encounter state changes and corpse loot) of the slice boot that ran encounters 1-7; encounter 0 (Nek'zali, DungeonEncounter 3470) went DONE in the previous boot of the same instance (lock completedEncountersMask 255 afterwards).

## Run 2 (scripted Nek'zali the Soulcoiler and Entombed Sentinels, Normal, difficulty 14)

- `venomous-abyss-abilities-boot1.log` (md5 250ec371bff45233538e1cfe6f7bc629): boot 1, instance 1. Full Nek'zali fight and full Entombed Sentinels fight through the 600 s Berserk; `venomous-abyss-abilities.check` 45 passed, 0 failed. Possession Barrage's fourth cast was 140.0 (3.5 s late, the event waited for the triggered Essence Rend channel), fixed before boot 2.
- `venomous-abyss-abilities-boot2.log` (md5 94a606205c35949ab40eb8dc08a01ddb): boot 2, instance 2 (fresh, after `unbind.test`). Nek'zali with the Barrage fix; in the Sentinels fight Blood of Ula'tek stopped its timeline at 269.7 s (the timeline returned when `UpdateVictim()` failed), fixed before boot 3. Check 38 passed, 7 failed (all Blood of Ula'tek counts).
- `venomous-abyss-abilities-boot3.log` (md5 ba4095e4587b4a8fe77a1ef5e10fd10e) and `venomous-abyss-abilities-boot3.check.out` (md5 77891fb0b64184efd7e703b2bf6ec702): boot 3, the final binary, fresh instance (`unbind-self.test`). Every Nek'zali line passes; the bots killed both Sentinels at about 392 s, before the fourth Stasis (406 s), the 600 s Berserk and stage 5, so those four lines fail in this boot (41 passed, 4 failed); boot 1 covers them.
- `nekzali-pull-20261204T094010Z.wth.log` (md5 84bc38c4e3e45af7f988c74c59f3eba9): the client's raid-difficulty answer for the boot 3 pull.
- `wcl-nekzali-normal.json` (md5 a3ac8d6fd1fbffa7db9f1b1c789d3879) and `wcl-sentinels-normal.json` (md5 edeb57eeef5fb9efeaadd134bd1bc2eb): Warcraft Logs v2 Normal (difficulty 3) kill fights, 6 reports each for DungeonEncounter 3470 and 3445: boss cast/begincast events relative to fight start, with target and caster health.

## Run 3 (scripted The Lost Explorers and Vashnik the Malignant, Normal, difficulty 14)

- `venomous-abyss-run3-boot4.log` (md5 6959227c5db6c7c3e3341583845632bf): boot 4, the final binary, a fresh instance (`unbind-out.test`): the Server.log lines "The Venomous Abyss" of the full The Lost Explorers fight (pull to DONE about 276 s, four Mor'zahi's Commands: Iku 61 s, Nama 121 s, Gebbo 181 s, Iku 241 s) and the full Vashnik fight (pull to DONE about 200 s, three 84 s sets, the first two venom sets killed with `venom-kill.test`). The trailing [3470] lines are a stray Nek'zali pull after Vashnik went DONE (a bot of the raid ran into Nek'zali), outside the acceptance.
- `venomous-abyss-run3-boot4.check.out` (md5 0c659f2da66b79ff5eac6c50d65a24d2): `venomous-abyss-abilities.check --since-boot` on boot 4: every The Lost Explorers and Vashnik line passes (lines 55-123, 126, 127); the Nek'zali and Entombed Sentinels lines (5-52) were not run in this boot (run 2 boot 1 and boot 3 cover them).
- `venomous-abyss-run3-boot3-rehearsal.log` (md5 d442df14f0840553a6eef650e6e469e7): boot 3, the rehearsal: the first pulls lost the encounter (the GM character toggled god mode off and died; one explorer evaded alone when the healer bot on its threat list died), then a full Explorers fight to DONE and a short Vashnik fight to DONE.
- `raid-form-20261204T180137Z.wth.log` (md5 744b72ae372dad3582afa89d31b5396c): the client's raid answer for boot 4 (11 members, raid, difficulty 14).
- `wcl-explorers-normal.txt` (md5 f22d3c94e3f69f4e336dcd23230026a2) and `wcl-vashnik-normal.txt` (md5 084e849282fcf364a265d7371a22d28f): Warcraft Logs Normal kill casts (and for Vashnik the clustered enemy damage by ability) of the six reports per encounter in `logs-normal.json`, from the spawn-recon cache, dumped by `wcl-cache-dump.py` (md5 42265fbe3390899fada9b1b1d265fb08).

## Run 4 (Sszorak 3420 and The Twin Fangs 3421)

Archive: `stacks/evidence-archive-2026-12-05/docs/evidence/i1373/`.

- `venomous-abyss-run4-boot5-final.log` (md5 dabdffff0d8e5960ab2a44766b36be20): the final binary (rev 8142c688059a), Server.log lines "The Venomous Abyss" of the boot that ran one full Sszorak fight (pull to DONE about 200 s: two sets, Howling Maelstrom 125-150 s, two sets again) and one full Twin Fangs fight (pull to DONE about 290 s: two sets, the submerge at 162.5 s, Vile Flood and Sanguine Storm at 168.5 s, two sets again). Trailing [3470] lines, if any, are stray Nek'zali pulls by wandering bots, outside the acceptance.
- `venomous-abyss-run4-boot5.check.out` (in the tree, md5 37d235c3f68f04c35ed43f9aac08b1b4): `observe i1373 check --since-boot venomous-abyss-abilities.check` on that boot; lines 124-180 (Sszorak, Twin Fangs, DBErrors, crash) all PASS (51); lines 5-123 are the earlier encounters, which this boot did not run.
- `venomous-abyss-run4-boot5-areatrigger-errors.log` (md5 d7ddd6484275b7fd919c62b539cd6b21): the Server.log ERROR lines "AreaTrigger ... not created. Invalid areatrigger create properties id" of that boot, one count per id.
- `raid-form-20261205T223811Z.wth.log` (md5 f4b681a07c686a3aea403aaeda997b8d): the client's raid answer for boot 5.
- `venomous-abyss-run4-boot4-rehearsal.log` (md5 0fea2664966504c8e3100c83458d4ba5), its check output `venomous-abyss-run4-boot4-rehearsal.check.out` (md5 9a594c37cbfc99ca952127c9473f281a) and `venomous-abyss-run4-boot4-rehearsal-areatrigger-errors.log` (md5 627e0387109968c84e0a4d3112077a70): the rehearsal on rev c750c83e6e1a, whose Twin Fangs set had a third Caustic Deluge at 162 s; it holds one aborted Twin Fangs pull (the GM character stayed at the entrance after a stray Escape opened the Game Menu, the bots pulled alone and the encounter reset at 36 s).
- `venomous-abyss-run4-boot2-rehearsal.log` (md5 b4a48becd24453b7802503d95e6ac3d6): rehearsal on rev 18fa94fdc612: a full Sszorak fight with the raid and a Twin Fangs fight that could not be killed (the client name search for Vexhul selects a Spawn of Vexhul).
- `venomous-abyss-run4-boot3-rehearsal.log` (md5 639c0c655fc1fce3ad82e25c09c2e1f9): rehearsal on rev 58665f4616c4: a Twin Fangs fight in which the Vile Flood found no player in its line (the GM character was not at the twins).

## Run 5 (The Coiled Altar 3429 and Ula'tek 3492)

Archive: `stacks/evidence-archive-2026-12-05/docs/evidence/i1373/`.

- `venomous-abyss-run5-boot1.log` (md5 8c71126661bdd3482142cf6ad151e93f): the Server.log lines "The Venomous Abyss" of boot 1 on rev 3705ab793df5: one full Coiled Altar fight (pull to DONE about 290 s: Stage One to Zul'jan's fall at 96.6 s, Stage Two to Malacrass's fall at 193.7 s, Intermission, Stage Three from 234.9 s, both dead at about 283 s) and one full Ula'tek fight (pull to DONE about 305 s, the Normal timeline of the Warcraft Logs kills).
- `venomous-abyss-run5-boot1.check.out` (in the tree, md5 3640d69cb06b247d597de577d6ad6f3d): `observe check --since-boot venomous-abyss-abilities.check` on that boot: 78 passed; every Coiled Altar and Ula'tek line passes (lines 197-258 and the two corpse-loot lines); the 154 failures are the other encounters' lines (not run in this boot) and line 259, the DBErrors line that matched `Table creature ... curHealthPct 100` for the Gore Rattle spawn, fixed in the migration afterwards (curHealthPct NULL; DBErrors clean on the next boot).
- `venomous-abyss-run5-boot1-areatrigger-errors.log` (md5 86717d1a20713cbb180c0f3726f4297e): the Server.log ERROR lines "AreaTrigger ... not created. Invalid areatrigger create properties id" of boot 1, one count per id (37932 x17 at Toxic Deluge, 38420 and 45050 at the Axegrinder cast, 41840 at the Axegrinder rise, 36424 and 2763 before the fights).
- `raid-form-20261206T020615Z.wth.log` (md5 468f4a71e62ee6c6df9c35fbdd6802a1): the client's raid answer for boot 1 (11 members, difficulty 14).

## Run 6 (areatrigger_create_properties for the raid's spells, leftover Journal loot)

Archive: `stacks/evidence-archive-2026-12-05/docs/evidence/i1373/`. Each window holds the Server.log lines "The Venomous Abyss" and "areatrigger" of one boot.

- `venomous-abyss-run6-boot3-twin-fangs.log` (md5 bb28c514e1b334464e926122739d044a): first rehearsal (a Twin Fangs pull on the first ground-effect build); the ground-effect script then skipped the line direction and the server crashed once at t=60 s inside a Coiling Ichor tick (a player killed by the tick was erased from the inside set during the iteration; the script now iterates a copy).
- `venomous-abyss-run6-boot5-twin-fangs-altar.log` (md5 a86fd3d9f62f5788af7c36bb5c1e7bd6): the build with the fix: a full Twin Fangs fight (Corrosive Spit 42733, Coiling Ichor 42488, Submerge slick 44108, Vile Flood 42841 each logged on a player) and a Coiled Altar fight to DONE (Axegrinder 41840 on players; Zul'jan corpse loot 268231). Zero "Invalid areatrigger create properties id" lines in that boot.
- `venomous-abyss-run6-boot6.check.out` (in the tree, md5 1322e19b85fac03067872d780e4563dc) and `venomous-abyss-run6-boot6-explorers.log` (md5 213dc3dc526dc45ffbdb4bc6e24b4ece): the final binary: a Lost Explorers pull (Bouncy Mushroom Bounce 43347, 78 lines, zero invalid-id errors). The check file's run 6 lines pass for the db rows, the invalid-id line and the Bounce line in this boot; the other encounters' lines (3421, 3429 lines and run 1-5 lines) belong to the earlier boots and show as FAIL in it.

## Run 7 (The Venomous Abyss trash: hostile faction and SmartAI, migration 2026_12_05_29)

Archive: `stacks/evidence-archive-2026-12-05/docs/evidence/i1373/`.

- `venomous-abyss-run7-trash-casts.log` (md5 6d8ead1ca9adc4beb783df6a5c9d8375, 33944 lines): the `SMART_ACTION_CAST` lines of map 3004 creatures and the `Spell::prepare: spell id N source E` lines of the trash entries (26xxxx), from the five worldserver boots of the run (the rotated Server.log files, one `# <file>` header per boot). A `SMART_ACTION_CAST` line is an attempt; a `Spell::prepare` line is a cast that passed the spell's own checks. From the boot that added the `result N` field (SpellCastResult; 0 = success) each attempt line carries its result.
- `venomous-abyss-run7-boot-final.check.out` (in the tree, md5 see the file listing): `observe check --since-boot venomous-abyss-abilities.check` on the last boot only; the run's 41 casts were spread over five boots, so most cast lines FAIL in it; the db lines, the DBErrors line and the `spells.cast FAIL` line pass. The per-spell table of the report is computed over the archive window.
- Client answers: `stacks/active/i1373-run7/client-evidence/*.wth.log` (the `evidence:` path of each `run-test`; the slice's own directory, not archived).

## Run 8 (wing gating, Zul'jarra lines, saved-lock fix, Ula'tek shared health, Normal clear)

Archive: `stacks/evidence-archive-2026-12-07/docs/evidence/i1373/`. Each window holds the Server.log lines "Venomous Abyss", "Zul'jarra" and "corpse loot" of one worldserver boot.

- `venomous-abyss-run8-boot1.log` (md5 f1a0bd1a0031a0b3adbbdf976c1e35f2): first pass on the pre-fix binary: Twin Fangs gated pull, Nek'zali to Sszorak DONE, Zul'jarra lines 312348/312359/312360/312361; its saved lock held `BossStates` as an object (writer bug), the restart logged "Boss states is not an array".
- `venomous-abyss-run8-boot3-wings.log` (md5 3ba633b415ff731ff9a08234b86f3429): fresh instance on the fixed writer: Nek'zali, Entombed Sentinels, The Lost Explorers, Vashnik, Sszorak DONE in journal order, Zul'jarra 312359 after Vashnik, 312360 + 312361 after Sszorak, Twin Fangs ungated.
- `venomous-abyss-run8-boot4-twin-fangs.log` (md5 3dc7b69cf3e0cf6dbf2a2c7d3a35870a): after the first restart: "saved lock loaded, bosses 0=DONE .. 4=DONE 5=NOT_STARTED ..", Twin Fangs ungated, Altar gated, The Twin Fangs IN_PROGRESS -> DONE, Altar and Ula'tek ungated.
- Boot 5 (after the second restart: saved lock 0..5 DONE, Altar IN_PROGRESS -> DONE, first Ula'tek attempt) was not archived before the next build restarted the worldserver; its lines are quoted in the report only.
- `venomous-abyss-run8-boot6-ulatek.log` (md5 b47097ef856f65330c10fedfb22670ef): Ula'tek and Gore Rattle on shared health, encounter 7 IN_PROGRESS -> DONE on Ula'tek's death.
- Client answers: `stacks/active/slice-i1373-run8/client-evidence/*.wth.log` (slice directory, not archived).

## Run 9 (boss spawn groups across a restart, per-creature shared-health guard, Gore Rattle dormant, Normal clear)

Archive: `stacks/evidence-archive-2026-12-07/docs/evidence/i1373/`. Each window holds the Server.log lines "Venomous Abyss", "Zul'jarra", "corpse loot" and "Boss states" of one worldserver boot.

- `venomous-abyss-run9-boot2-wings.log` (md5 947881f200dd6d22dbc75746007a6e3a, 455 lines): one Normal (14) instance, GM character Rayna and ten level-90 bots in the raid: every boss creature's "spawned ... NOT_STARTED" line, Nek'zali, Entombed Sentinels, The Lost Explorers, Vashnik, Sszorak IN_PROGRESS -> DONE in journal order, Zul'jarra 312348/312359/312360/312361, Twin Fangs ungated, the corpse loot of each (to Sarsam, Halsey, Vpdkrune, Hrwarr, Kevyn). `venomous-abyss-gating-run9-boot2.check.out`: the gating check on this window, 11 PASS.
- `venomous-abyss-run9-boot3-restart-clear.log` (md5 78a2d8a13c185a68a93662f5f4cb7538, 360 lines): after the restart with the bots parked in Stormwind: "saved lock loaded, bosses 0=DONE .. 4=DONE", no "spawned" line for any boss of encounters 0-4 while the GM character stood at each spot, Ithraz/Vexhul spawned and ungated; The Twin Fangs (one reset when the GM character, without god mode after the login, was killed by them), The Coiled Altar and Ula'tek IN_PROGRESS -> DONE; Ula'tek's dormant Stage Two with Ula'tek and Gore Rattle both at 87.0% and the damage to both dropped. `venomous-abyss-restart-run9-boot3.check.out` (16 PASS) and `venomous-abyss-run9-clear-run9-boot3.check.out` (14 PASS; the 5 FAIL lines are the wing bosses' items, which the bots that received them never looted).
- Client answers: `stacks/active/slice-i1373-run9/client-evidence/*.wth.log` (the `evidence:` path of each `run-test`; the slice's own directory, not archived).
