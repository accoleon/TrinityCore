# i1370-run5 raw windows

Raw logs and client request/reply logs are archived outside the tree under
`stacks/evidence-archive-2026-12-04/docs/evidence/i1370-run5/` (slice i1370e). Every file below is cited by path and md5.

| file | md5 | what it holds |
|---|---|---|
| Server-final-boot.log | e1e2eae1aa17575d423e29119bd85519 | the boot of binary 8683db477118 (branch commit): run5.check 11/11, the over-time +10, `.mythicplus seasonbest 10` and the relogs, the mailed item, `lootlevels` with the track ranks |
| Server-boot-runs-plus2-plus10.log | 3ff6f1a42ba15931429a404411fc55ac | the boot before (binary d5687af9d86c+, without the mailed-item fix): the timed +2 and the timed +10 |
| Server-boot-rank1-lootlevels.log | fdf105647f565e53e1424faa24fcdc79 | `lootlevels 249` from the bonus tree alone (rank 1 of each track): 292 to +5, 305 from +6 |
| GM.log | bc62e9f6c66cb331b2497b99d2a61b07 | every GM command run |
| run5-check-output.txt | 6dc75d6c12676bdf7f72b3854fec77e3 | `observe i1370e check --since-boot run5.check` |
| web/expcarry.html | 27acc5e94e08ffe950748c065fa93c42 | the Season 2 end-of-run item level table the track ranks follow |
| client-evidence/*.wth.log | see `md5sum` in the archive | one request/reply log per run-test |

Key lines of Server-boot-runs-plus2-plus10.log: 20389 Rayna +2 in time run score 164.0, rating 0.0 -> 164.0; 20390-20391
two items at item level 295; 24621 Rayna +10 in time run score 321.4, previous best 164.0, rating 164.0 -> 321.4;
24622-24623 two items at item level 311.
Key lines of Server-final-boot.log: 16117 login rating 321.4; 16157 mailed +10 item at item level 311; 20351 Rayna +10 over
time run score 300.7, dungeon best stays 321.4; 20352 one item at item level 311; 20387 and 20446 login after
`seasonbest 10` rating 2570.0; 20511 `lootlevels 249`.

Client replies: run-plus2-timed-after (req 21-26): completion old 0 new 164, GetOverallDungeonScore 164, GetSeasonBestForMap(249)
level 2 score 164, rating summary 164, two bag items at item level 295. run-plus10-timed-from-font (req 52-57): completion old
164 new 321, GetOverallDungeonScore 321, season best +10 321, one bag item at 311. run-plus10-overtime-from-font (req 19-21):
onTime false, old 321 new 321. seasonbest-relog-tail (req 26-29): GetOverallDungeonScore 2570, 8 rating summary runs.

Staging notes: the Font of Power soft-interact target is missing on the first arrival in most runs, and once
C_ChallengeMode.StartChallengeMode() returned false with the keystone slotted and no CMSG sent; the `*-from-font.test`
and `*-from-start.test` files resume there. The tests' first score step was a `wait-log` for an elapsed time of exactly
1500 s; the console steps between the timer and the last boss take about 4 s, so run-plus2-timed-after.test re-ran the
checks after the run. Before the relog, GetOverallDungeonScore() kept 321 after `seasonbest 10` while
GetPlayerMythicPlusRatingSummary read 2570; `.mythicplus probecomplete Rayna f1234 u5 b0 b0 b0 F M` then set
GetOverallDungeonScore() to 1234: the client takes the overall rating from SMSG_CHALLENGE_MODE_COMPLETE's NewDungeonScore
and from the login update fields, not from a later ActivePlayerData DungeonScore change.
