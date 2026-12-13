# Raw windows (archived outside the tree)

Archive root: `stacks/evidence-archive-2026-12-13/docs/evidence/i1778b-cd/`

| file | md5 | what |
|---|---|---|
| baseline/Server.log | b59acaff001574d110fcb10b4b0da9dc | worldserver log of the baseline boot (rev eb2a7eec36), qa-qe pulls |
| baseline/bots-events-cut.sqlite | 061306bf3ccae7e9075cb5db5df37f9d | Combat/Group events 1797156141479-1797157602488 ms ±5 s, encounter rows |
| after/Server.log | 8c2fa92b92be383d3624f58d40bbb1d8 | worldserver log of the after boot (rev 12e622ff99), sa-se pulls |
| after/bots-events-cut.sqlite | 403f36c30d2be67414362f26f73ce807 | Combat/Group events 1797157805491-1797159024759 ms ±5 s, encounter rows |
| after2/Server.log | 669bc545ccbdb17055e49d2d976d434c | worldserver log of the after2 boot (rev 9cd04e90a3), ta-te pulls |
| after2/bots-events-cut.sqlite | c1cd3621b5361042bc651f94b3c3ceea | Combat/Group events 1797191152030-1797192351000 ms ±5 s, encounter, encounter_player and encounter_death rows (cd_pulls.py runs on it alone) |

`scripts/cd_pulls.py <cut.sqlite> <label> --since-ms S --until-ms E --suffixes ...` re-derives `<run>/pulls.txt`.
| b10/Server-wave1.log | 0487af2ada81d29788957fb12455351c | worldserver log of b10 wave 1 (rev c75a70a288 = eb2a7eec36 + baseline restore SQL), ua-ue pulls |
| a10/Server-wave2.log | 216c54ba5d3bc8cb46ddc4eb6d37e7d0 | worldserver log of a10 wave 2 (rev e37d6942f7 = 40fe178778 with its migrations renamed), va-ve pulls |
| b10/Server-wave3.log | 4d6422dd174d173e280da38d240c4305 | worldserver log of b10 wave 3 (rev 7aaa71e8c8 = eb2a7eec36 + baseline restore SQL), wa-we pulls |
| a10/Server-wave4.log | 7c74b9e2f05403fa2a63a15db87b67e2 | worldserver log of a10 wave 4 (rev 0f224dbafc = 40fe178778 with its migrations renamed), xa-xe pulls |
| b10a10-events-cut.sqlite | b5d14035a16ccc16da91e190de38aeec | encounters 31-70 (encounter, encounter_player, encounter_death) and their Combat.heal window/cooldown_used/tank_low/raid_low/raid_damage/to_tank, Group.controller order/cooldown_plan/external_plan and group raid cooldown cast_verified events, 1797194017867-1797198906569 ms (cd_pulls.py runs on it alone) |

`scripts/cd_pulls.py <cut.sqlite> <label> --since-ms 0 --suffixes ...` re-derives `b10/` and `a10/`;
`scripts/compare.py --base b10/pulls-wave1.json,b10/pulls-wave3.json --after a10/pulls-wave2.json,a10/pulls-wave4.json`
re-derives `compare-b10-a10.txt`.
