Item 1716, Devourer demon hunter against a representative raid finder Nek'zali (3470) Devourer player. Slice i1716dvr (branch slice/i1716dvr, bots 1d49969899 base; no C++ or SQL change). bots.conf of the slice: Bot.Stage.SkipFinderItemLevel = 1, Bot.Raid.Enabled = 1 (set, worldserver restarted, then staged).

Player: aZvACfgMB32thFwY fight 7 (Devourer actor 197; raid finder character ranking #44 of 800 by dps, 190.8 k/s, item level 327; the raid's 25 players, 0 deaths, kill 173.2 s, one Devourer in the raid). Void-Scarred tree (talent entries 136606-136623 held, as Zalam). The raid finder Devourer sample at item level 325-334 reads about 190 k/s at the median (earlier roadmap note), so #44 is the item-level-matched median; the roadmap's #121 (GKQL81fcx2JB7vaM#4, 169.5 k/s, item level 329) is a 23-player kill with 1 death and three Devourers (which one was ranked is not stored); #68 (A8qtkQVjGYR1TzNv#20, item level 335) holds the other hero tree. The bot item level is 327.6 against Zalam's 334.8; the sample's players at 334-336 with Void-Scarred are Zalam only among the stored kills. Raid finder spec median (telemetry --wcl, n 19 kills): 110.8 k/s.
Its reference is stored at docs/reference/wcl/nekzali-the-soulcoiler-aZvACfgMB32thFwY-7.{json,txt,stage} in this slice (wcl-ref export --report aZvACfgMB32thFwY --fight 7; the root store is not written).

Staging: cx.stage / cy.stage = remeasure5/cx.stage / cy.stage (Qd8PDF6ZC7MtLWXG#22 roster) with the Devourer block replaced by the player's runes, talents and gear (name Zalam<suffix>, BloodElf Male as Zalam, to stay in the Horde roster; the player is a Night Elf); rep.stage = cx + cy; qd8-rep.stage = cx.stage. The report has no flask aura for the player, so the block has no `.bots give` line (Zalam's block carried a flask). Re-pulls: cx.stage --suffix r, cy.stage --suffix s.
No Yr#1 copy: the YrXcwT3CxzbGtPQg#1 roster (remeasure5 p/q.stage) holds no Devourer bot, so there is nothing to swap; every copy is a Qd8#22 roster.

Kills (25 players, 0 deaths; closed-kill-lines.txt; band of the player's kill 173.2-216.5 s):
| copy | enc | kill s | band | targets | Devourer k/s | vs player 190.8 | vs Zalam 288.7 | vs spec median 110.8 |
| cy | 1 | 184.0 | in | 18 | 163.1 | 0.86 | 0.56 | 1.47 |
| cx | 2 | 184.5 | in | 17 | 148.6 | 0.78 | 0.51 | 1.34 |
| cy re-pull (s) | 3 | 175.3 | in | 18 | 154.0 | 0.81 | 0.53 | 1.39 |
| cx re-pull (r) | 4 | 177.5 | in | 18 | 147.9 | 0.78 | 0.51 | 1.34 |
Pooled: median 0.795 (0.78-0.86) of the player, worst 0.78; median 0.52 of Zalam; median 1.37 of the spec median. Two of four copies in 0.8-1.25, median 0.795 just under the lower bound.

Per-ability (Devourer against the player; per second, ours/ref over the four copies; enc*-rep-ref-players.txt, "against DemonHunter-Devourer 1"):
- Reap 0.50-0.74 per s (18 casts vs 21, per cast 150-210 k vs 241 k): the largest gap, 29.2 k/s in the reference.
- The Hunt 0.37-0.55 (0-1 casts vs 2; per cast 1.17-1.43 M vs 1.57 M).
- Collapsing Star 0.56-0.75 (4-5 casts vs 6, per cast 0.9-1.0).
- Cull 0.72-1.06 (11-16 casts vs 18; per cast 288-410 k vs 294 k).
- Void Ray 1.12-1.22 and Soul Immolation 0.80-1.24 above the reference; Consume Soul 1.2-1.8 (heal-tagged row); Leech 0 of 4.4 k/s (no healing-row source), First In, Last Out and Omnium Folio missing (trinkets, healing rows).
Files: encN-rep-ref-players.{txt} = `telemetry i1716dvr encounter N --ref <player json> --players --stage <roster>.stage`; encN-zalam-ref-players.txt same against Qd8PDF6ZC7MtLWXG#22; encN-wcl.txt = `--wcl --difficulty raid-finder`. enc1/enc3 are the cy rosters (stage files cy.stage, cy-s.stage), enc2/enc4 the cx rosters (cx.stage, cx-r.stage).
Odd: the telemetry encounter ids 1 and 2 are swapped against the stage order (instance 2 is the cy roster); the first telemetry run used the wrong stage file and was redone.
