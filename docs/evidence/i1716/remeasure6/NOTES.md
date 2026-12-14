Remeasure 6: four concurrent raid finder Nek'zali (3470) raids on slice i1716m7 (branch slice/i1716m7, bots tip b120c46aeb, evidence-only, no C++/SQL change). bots.conf of the slice: Bot.Stage.SkipFinderItemLevel = 1, Bot.Raid.Enabled = 1 (set, worldserver restarted, then staged; the slice was created without --stage for that reason).

Staging: remeasure6.stage = remeasure5.stage with the Devourer block of the two Qd8PDF6ZC7MtLWXG#22 rosters (cx, cy) replaced by the representative player aZvACfgMB32thFwY#7 (devourer-rep/cx.stage, cy.stage on bots; no flask line). Yr#1 rosters p and q unchanged (they hold no Devourer). 832 lines, 832 ok, 0 failed. cx/cy/p/q.stage are its four parts; re-pull copies (stack.sh stage --suffix): cy-repull-s (suffix s), p-repull-t (suffix t), q-repull-r (suffix r), each with a different suffix, all unique after the 12-character cut.

Kills (Server.log closed-kill lines: closed-kill-lines.txt; the Qd8 band is 192.0-240.0 s, the Yr#1 band 156.1-195.2 s). Telemetry encounter ids do not follow stage order; matched by instance and roster names (enc 1 = cy, 2 = cx, 3 = p, 4 = q).
| copy | roster | enc | kill s | band s | verdict | targets | deaths | players |
| c-x | Qd8#22 cx | 2 | 178.7 | 192.0-240.0 | faster | 16 | 0 | 25 |
| c-y first | Qd8#22 cy | 1 | 171.7 | | faster | 16 | 1 (Horbroumcy, Soulcoil Rite 1:54) | 25 | not counted
| c-y re-pull (s) | | 5 | 164.7 | 192.0-240.0 | faster | 15 | 0 | 25 |
| d-p first | Yr#1 p | 3 | 147.8 | | faster | 15 | 1 (Kiatoxp, Soulcoil Rite 1:45) | 25 | not counted
| d-p re-pull (t) | | 7 | 145.6 | 156.1-195.2 | faster | 13 | 0 | 25 |
| d-q first | Yr#1 q | 4 | 152.8 | | faster | 17 | 1 (Kiatoxq, Soulcoil Rite 1:52) | 25 | not counted
| d-q re-pull (r) | | 6 | 145.2 | 156.1-195.2 | faster | 5 | 0 | 25 |
All four counted kills (enc 2, 5, 7, 6) are 25-player, 0-death kills faster than the band. The three re-pulled copies each lost the Fury Warrior to Soulcoil Rite on the first pull. Earlier-wave copies re-queued into Encounter 3421 (excluded). d-q's re-pull killed with 5 targets (remeasure 5: 19), a short fight with fewer adds.

Files: <copy>-ref-players.{txt,json} = `telemetry encounter <id> --ref <Qd8PDF6ZC7MtLWXG#22 | YrXcwT3CxzbGtPQg#1> --players --stage <roster>.stage`; c-x/c-y-rep-ref-players.txt = same with `--ref .../nekzali-the-soulcoiler-aZvACfgMB32thFwY-7.json` (the Devourer is read from it); <copy>-wcl.{txt,json} = `--wcl --difficulty raid-finder`; <copy>-rawheal.json + healers-raw.txt = rawheal.py (our raw healing from encounter_spell heal amount + overheal + absorb amount over the pull length; the reference player's from the cached Warcraft Logs Healing table of the reference fight, total + overheal over the fight time); summarize.py -> summary.txt (spec table with verdicts, remeasure 5 beside, failing specs, gaps, top 3 abilities of failing specs). The ability tables behind the top-3 losses are effective healing (the telemetry ability rows carry no overheal).

Verdicts (summary.txt): pass 20 of 23 specs, fail Blood Death Knight, Restoration Druid, Restoration Shaman.
- Devourer (against aZvACfgMB32thFwY#7): 0.82 / 0.84, median 0.83 pass; against Zalam 0.55 (remeasure 5: 0.64); against the spec median 1.43.
- Healers on raw hps (median over copies): Restoration Druid 0.71 FAIL (copies 0.65, 0.73, 0.86, 0.69), Restoration Shaman 0.61 FAIL (0.48, 0.73), Holy Paladin 0.81 pass (borderline: 0.51, 0.74, 0.87, 0.92), Priest-Holy 0.83 pass, Discipline 0.97 pass, Mistweaver 0.95 pass. Effective-healing ratios are much higher for several bots (Resto Shaman 0.96 / 1.79, Holy Paladin up to 1.67 on effective): their overheal share is low against the reference, i.e. raw gap = the reference casts more heals that overheal (the contract measure).
- Blood Death Knight 0.74 (0.71, 0.77): top losses by ability (damage, k/s per bot, ours / reference): Vampiric Strike 3.85 / 6.06 (14 casts against 24), Blood Boil 4.51 / 6.06; only two abilities lose, the rest is Melee 13.0 / 9.65 and Death Strike above the reference. Active time 107.4 s / 155.0 s against the reference in the d-q copy.
- Priest-Holy only appears in the Yr#1 copies (2 bots), Mistweaver, Preservation absent in Yr copies; Preservation Evoker is in no roster.

Odd: (1) summarize.py reads the ability columns by their header positions (the remeasure 5 parser took the wrong columns for rows with a blank per_cast; remeasure 5's top-3 table can be affected); (2) the Arms ref column (single reference player) reads 1.7-18 against its own reference and is not used, Arms is judged on the spec median 0.89; (3) the `shr` column (raid healing share ratio of remeasure 5) is kept as a diagnostic: Resto Shaman 1.35, Mistweaver 1.30 above reference; raw hps is the contract.
