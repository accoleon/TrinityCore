Remeasure 7 (final): two waves of four concurrent raid finder Nek'zali (3470) raids on slice i1716m8 (branch slice/i1716m8, bots tip af111e03bc, evidence only, no C++ or SQL change). bots.conf of the slice: Bot.Stage.SkipFinderItemLevel = 1, Bot.Raid.Enabled = 1 (set before the build/restart, then staged).

Staging: waveA.stage = remeasure6.stage (832 lines, 832 ok, 0 failed). Wave A rosters were parked (`bots logout`, 100 names, `bots list` showed none) before wave B. waveB.stage = cx.stage + suffix s, cy.stage + t, p.stage + u, q.stage + v (stage-library suffix, concatenated; 832 lines, 832 ok); a script checked that the 200 names of both waves are distinct after the 12-character cut (one distinct suffix per roster, since cx and cy cut to the same base). Wave B was parked, then the one copy with a death (cy-t, encounter 7: Hizeiscyt, Ret Paladin, Soul Transfer by Echo of Jawae at 1:45, 171.6 s) was re-pulled once as cy-w (`stack.sh stage --suffix w`, 204 lines ok), encounter 9, 0 deaths, not counted twice.

Encounter ids do not follow stage order; matched by roster names (encounter_player names): wave A: 1 = p, 2 = cy, 3 = cx, 4 = q; wave B: 5 = q-v, 6 = cx-s, 7 = cy-t (death, not counted), 8 = p-u, 9 = cy-w (re-pull). Copy labels: <roster>-a = wave A, <roster>-b = wave B (c-y-b = cy-w).

Kills (closed-kill-lines.txt; kills.check + kills.check.out: 11 passed, 0 failed):
| copy | enc | kill s | band s | deaths | targets |
| c-x-a | 3 | 179.8 | 192.0-240.0 faster | 0 | 16 |
| c-x-b | 6 | 175.7 | faster | 0 | 16 |
| c-y-a | 2 | 181.1 | faster | 0 | 16 |
| c-y-b (cy-w) | 9 | 184.0 | faster | 0 | 16 |
| d-p-a | 1 | 151.7 | 156.1-195.2 faster | 0 | 19 |
| d-p-b | 8 | 141.5 | faster | 0 | 5 |
| d-q-a | 4 | 142.9 | faster | 0 | 9 |
| d-q-b | 5 | 136.4 | faster | 0 | 5 |
(cy-t, enc 7: 171.6 s, 1 death, not counted.) All eight counted kills are 25-player, 0-death kills faster than their band.

Files: gen.sh (telemetry encounter --ref --players --stage / --wcl --difficulty raid-finder / rawheal.py per copy; the Devourer against the representative player aZvACfgMB32thFwY#7, ../devourer-dr4 json, `<lab>-rep-ref-players.txt`); summarize.py -> summary.txt (spec table with verdicts, remeasure 6 beside, failing specs, gap, top 3 abilities); cooldowns.py -> cooldowns.txt (first boss cast of each major cooldown against the reference first cast, trash casts; major = the sweep set GATED/ALREADY of ../boss-cooldowns/compare.py); extras.py -> extras.txt (per-bot healer raw ratio per copy, end-of-pull mana from Encounter.pull.power, active time of the failing specs).

Verdicts: see summary.txt. The verdict column applies the contract: spec ratio = summed dps (healers: summed raw healing per second) of the spec's bots in a roster over the reference players', median over the eight copies; above 1.25 passes inside 0.8-1.25 of the spec median; Devourer against aZvACfgMB32thFwY#7; Arms on the spec median; healers on raw healing per second.
