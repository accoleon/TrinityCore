# mplus-compare: each key's log against /home/accoleon/.claude-personal/jobs/dfafac33/tmp/zbf.sqlite, /home/accoleon/.claude-personal/jobs/dfafac33/tmp/zbg.sqlite, /home/accoleon/.claude-personal/jobs/dfafac33/tmp/zbh.sqlite

Command: `mplus-compare topped --ours /home/accoleon/.claude-personal/jobs/dfafac33/tmp/zbf.sqlite --ours /home/accoleon/.claude-personal/jobs/dfafac33/tmp/zbg.sqlite --ours /home/accoleon/.claude-personal/jobs/dfafac33/tmp/zbh.sqlite --out /tmp/topall`

- log 24504698: second 0 is the start of the key's timer, fight second 8.6 (the fight's 1707.2 s less the clear time's 1698.6 s)
- log 26218741: second 0 is the start of the key's timer, fight second 6.7 (the fight's 1548.9 s less the clear time's 1557.2 s without 15 s for deaths)
- log 27700909: second 0 is the start of the key's timer, fight second 8.1 (the fight's 1565.0 s less the clear time's 1586.8 s without 30 s for deaths)
- log 27915621: second 0 is the start of the key's timer, fight second 8.2 (the fight's 1637.1 s less the clear time's 1673.9 s without 45 s for deaths)

## Paladin-Holy, log 24504698: how full the healer keeps its party; every cell log / ours over 12 keys

- source: in combat: a blow by or on the party, gaps up to 5 s closed; % of maximum health
- source: a log's health stands between its events, ours is sampled twice a second and at every hit and heal

### Member seconds in combat

| part | role | member s a key | at 99 % and more | under 90 % | under 70 % | under 50 % |
|---|---|---|---|---|---|---|
| all | tank | 1506 / 1634 | 56 / 73 | 32 / 14 | 9.4 / 2.9 | 3.0 / 0.6 |
| all | healer | 1506 / 1634 | 56 / 71 | 31 / 18 | 11 / 5.5 | 3.2 / 1.3 |
| all | dps | 4518 / 4900 | 62 / 71 | 26 / 18 | 9.8 / 4.8 | 2.2 / 0.9 |
| first gather: draw | tank | 21 / 22 | 35 / 83 | 52 / 4.7 | 11 / 0.3 | 2.4 / 0.0 |
| first gather: draw | healer | 21 / 22 | 100 / 94 | 0.0 / 3.4 | 0.0 / 0.0 | 0.0 / 0.0 |
| first gather: draw | dps | 64 / 65 | 75 / 88 | 13 / 4.2 | 0.4 / 0.1 | 0.0 / 0.0 |
| first gather: stand | tank | 60 / 62 | 77 / 73 | 19 / 14 | 2.9 / 2.6 | 2.5 / 0.2 |
| first gather: stand | healer | 60 / 62 | 74 / 78 | 19 / 12 | 2.1 / 2.3 | 0.0 / 0.5 |
| first gather: stand | dps | 180 / 186 | 64 / 72 | 23 / 17 | 6.0 / 3.1 | 1.0 / 0.7 |
| first gather: walk | tank | 3.0 / 3.2 | 100 / 99 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| first gather: walk | healer | 3.0 / 3.2 | 100 / 99 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| first gather: walk | dps | 9.0 / 9.8 | 69 / 80 | 25 / 17 | 17 / 4.1 | 5.6 / 0.2 |
| second gather: draw | tank | 7.0 / 11 | 7.1 / 65 | 82 / 16 | 32 / 5.0 | 7.1 / 0.2 |
| second gather: draw | healer | 7.0 / 11 | 100 / 94 | 0.0 / 2.2 | 0.0 / 0.0 | 0.0 / 0.0 |
| second gather: draw | dps | 21 / 34 | 98 / 94 | 0.0 / 4.2 | 0.0 / 0.4 | 0.0 / 0.0 |
| second gather: stand | tank | 58 / 23 | 65 / 81 | 16 / 9.0 | 2.6 / 0.1 | 0.0 / 0.0 |
| second gather: stand | healer | 58 / 23 | 68 / 80 | 23 / 12 | 0.9 / 1.5 | 0.0 / 0.4 |
| second gather: stand | dps | 176 / 68 | 77 / 83 | 17 / 10 | 3.3 / 2.2 | 0.0 / 0.0 |
| second gather: walk | tank | 0.5 / 2.1 | 100 / 100 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| second gather: walk | healer | 0.5 / 2.1 | 100 / 95 | 0.0 / 4.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| second gather: walk | dps | 1.5 / 6.3 | 100 / 90 | 0.0 / 9.9 | 0.0 / 1.3 | 0.0 / 0.0 |
| third gather: draw | tank | 18 / 32 | 2.8 / 83 | 97 / 6.6 | 28 / 0.6 | 9.7 / 0.2 |
| third gather: draw | healer | 18 / 32 | 100 / 91 | 0.0 / 3.5 | 0.0 / 0.1 | 0.0 / 0.0 |
| third gather: draw | dps | 54 / 95 | 89 / 93 | 11 / 4.1 | 0.0 / 0.8 | 0.0 / 0.0 |
| third gather: stand | tank | 93 / 61 | 51 / 59 | 42 / 24 | 16 / 6.0 | 4.0 / 1.5 |
| third gather: stand | healer | 93 / 61 | 42 / 63 | 42 / 26 | 16 / 7.5 | 6.7 / 2.6 |
| third gather: stand | dps | 278 / 184 | 53 / 66 | 36 / 22 | 18 / 6.9 | 5.5 / 1.4 |
| The Hoardmonger: boss | tank | 135 / 176 | 37 / 53 | 49 / 30 | 12 / 6.6 | 1.5 / 0.9 |
| The Hoardmonger: boss | healer | 135 / 176 | 48 / 58 | 40 / 30 | 23 / 11 | 8.2 / 3.4 |
| The Hoardmonger: boss | dps | 404 / 527 | 52 / 55 | 39 / 33 | 21 / 11 | 3.3 / 2.1 |
| walk to the valley: walk | tank | 1.0 / 2.9 | 0.0 / 82 | 100 / 4.4 | 100 / 2.2 | 100 / 0.0 |
| walk to the valley: walk | healer | 1.0 / 2.9 | 100 / 60 | 0.0 / 10 | 0.0 / 4.4 | 0.0 / 1.5 |
| walk to the valley: walk | dps | 3.0 / 8.6 | 33 / 92 | 0.0 / 6.3 | 0.0 / 2.7 | 0.0 / 0.0 |
| valley: draw | tank | 57 / 45 | 42 / 72 | 42 / 16 | 11 / 3.2 | 2.2 / 0.5 |
| valley: draw | healer | 57 / 45 | 66 / 82 | 28 / 10 | 11 / 2.2 | 6.1 / 0.5 |
| valley: draw | dps | 171 / 136 | 77 / 88 | 13 / 5.2 | 0.0 / 0.2 | 0.0 / 0.1 |
| valley: stand | tank | 40 / 46 | 52 / 81 | 32 / 8.8 | 11 / 2.8 | 5.6 / 0.5 |
| valley: stand | healer | 40 / 46 | 68 / 79 | 29 / 13 | 6.9 / 3.3 | 0.0 / 0.5 |
| valley: stand | dps | 120 / 137 | 70 / 85 | 21 / 6.8 | 8.8 / 1.6 | 1.7 / 0.3 |
| valley: walk | tank | 1.0 / 3.8 | 100 / 100 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| valley: walk | healer | 1.0 / 3.8 | 100 / 100 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| valley: walk | dps | 3.0 / 11 | 100 / 84 | 0.0 / 7.9 | 0.0 / 5.5 | 0.0 / 2.4 |
| snow field: draw | tank | 40 / 77 | 45 / 62 | 47 / 22 | 22 / 7.1 | 5.6 / 2.5 |
| snow field: draw | healer | 40 / 77 | 100 / 72 | 0.0 / 15 | 0.0 / 3.6 | 0.0 / 0.7 |
| snow field: draw | dps | 121 / 230 | 95 / 73 | 3.5 / 15 | 0.0 / 3.7 | 0.0 / 0.8 |
| snow field: stand | tank | 102 / 107 | 58 / 74 | 29 / 14 | 9.6 / 4.3 | 3.9 / 2.0 |
| snow field: stand | healer | 102 / 107 | 42 / 69 | 43 / 14 | 6.1 / 3.4 | 0.0 / 0.4 |
| snow field: stand | dps | 305 / 321 | 62 / 74 | 18 / 10 | 2.4 / 1.1 | 0.3 / 0.2 |
| snow field: walk | tank | 0.5 / 2.2 | 100 / 96 | 0.0 / 3.8 | 0.0 / 0.0 | 0.0 / 0.0 |
| snow field: walk | healer | 0.5 / 2.2 | 100 / 100 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| snow field: walk | dps | 1.5 / 6.6 | 100 / 97 | 0.0 / 0.3 | 0.0 / 0.0 | 0.0 / 0.0 |
| ridge: draw | tank | 15 / 18 | 13 / 66 | 57 / 17 | 48 / 4.4 | 16 / 0.1 |
| ridge: draw | healer | 15 / 18 | 100 / 94 | 0.0 / 3.3 | 0.0 / 0.1 | 0.0 / 0.0 |
| ridge: draw | dps | 46 / 54 | 100 / 98 | 0.0 / 1.7 | 0.0 / 0.2 | 0.0 / 0.0 |
| ridge: stand | tank | 184 / 170 | 47 / 69 | 36 / 13 | 8.8 / 2.6 | 3.0 / 0.3 |
| ridge: stand | healer | 184 / 170 | 28 / 44 | 35 / 33 | 11 / 8.0 | 2.2 / 1.5 |
| ridge: stand | dps | 551 / 509 | 36 / 42 | 37 / 33 | 9.6 / 7.1 | 2.0 / 1.0 |
| Sentinel of Winter: boss | tank | 146 / 190 | 75 / 87 | 16 / 3.0 | 0.2 / 0.0 | 0.2 / 0.0 |
| Sentinel of Winter: boss | healer | 146 / 190 | 69 / 82 | 24 / 10 | 4.6 / 1.1 | 0.0 / 0.0 |
| Sentinel of Winter: boss | dps | 436 / 571 | 76 / 82 | 19 / 10 | 5.1 / 1.6 | 0.9 / 0.1 |
| walk to the stairs: walk | tank | 0.2 / 0.7 | 100 / 100 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| walk to the stairs: walk | healer | 0.2 / 0.7 | 100 / 100 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| walk to the stairs: walk | dps | 0.8 / 2.1 | 100 / 100 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| stairs and causeway: draw | tank | 6.5 / 8.3 | 100 / 63 | 0.0 / 25 | 0.0 / 3.8 | 0.0 / 0.3 |
| stairs and causeway: draw | healer | 6.5 / 8.3 | 100 / 84 | 0.0 / 15 | 0.0 / 10 | 0.0 / 2.0 |
| stairs and causeway: draw | dps | 20 / 25 | 100 / 85 | 0.0 / 15 | 0.0 / 7.4 | 0.0 / 1.1 |
| stairs and causeway: stand | tank | 57 / 50 | 37 / 57 | 52 / 24 | 17 / 3.4 | 7.9 / 0.9 |
| stairs and causeway: stand | healer | 57 / 50 | 41 / 67 | 55 / 22 | 27 / 7.9 | 3.9 / 1.8 |
| stairs and causeway: stand | dps | 172 / 149 | 42 / 75 | 42 / 16 | 16 / 4.0 | 0.6 / 0.3 |
| stairs and causeway: walk | tank | 1.0 / 4.2 | 0.0 / 87 | 100 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| stairs and causeway: walk | healer | 1.0 / 4.2 | 100 / 30 | 0.0 / 18 | 0.0 / 0.0 | 0.0 / 0.0 |
| stairs and causeway: walk | dps | 3.0 / 13 | 67 / 57 | 0.0 / 25 | 0.0 / 1.6 | 0.0 / 0.0 |
| stairs and causeway 2: draw | tank | 2.8 / 12 | 55 / 45 | 36 / 26 | 18 / 1.8 | 0.0 / 0.7 |
| stairs and causeway 2: draw | healer | 2.8 / 11 | 100 / 74 | 0.0 / 17 | 0.0 / 4.2 | 0.0 / 1.1 |
| stairs and causeway 2: draw | dps | 8.2 / 35 | 70 / 78 | 0.0 / 14 | 0.0 / 5.6 | 0.0 / 0.2 |
| stairs and causeway 2: stand | tank | 93 / 68 | 37 / 58 | 48 / 25 | 14 / 4.8 | 5.7 / 0.5 |
| stairs and causeway 2: stand | healer | 93 / 68 | 31 / 55 | 57 / 35 | 34 / 13 | 15 / 4.2 |
| stairs and causeway 2: stand | dps | 278 / 204 | 39 / 58 | 48 / 30 | 30 / 9.7 | 8.5 / 1.4 |
| stairs and causeway 2: walk | tank | 1.8 / 3.1 | 0.0 / 95 | 0.0 / 4.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| stairs and causeway 2: walk | healer | 1.8 / 3.1 | 100 / 82 | 0.0 / 8.6 | 0.0 / 0.0 | 0.0 / 0.0 |
| stairs and causeway 2: walk | dps | 5.2 / 9.4 | 100 / 89 | 0.0 / 3.5 | 0.0 / 0.0 | 0.0 / 0.0 |
| Loa Speaker Nanea: stand | tank | 109 / 33 | 82 / 90 | 8.0 / 4.0 | 2.3 / 0.1 | 1.1 / 0.0 |
| Loa Speaker Nanea: stand | healer | 109 / 33 | 66 / 75 | 30 / 19 | 7.8 / 4.5 | 0.5 / 2.1 |
| Loa Speaker Nanea: stand | dps | 326 / 99 | 63 / 77 | 25 / 17 | 10 / 5.3 | 3.0 / 0.8 |
| Loa Speaker Nanea: walk | tank | 0.5 / 19 | 100 / 97 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| Loa Speaker Nanea: walk | healer | 0.5 / 19 | 0.0 / 91 | 0.0 / 0.2 | 0.0 / 0.0 | 0.0 / 0.0 |
| Loa Speaker Nanea: walk | dps | 1.5 / 56 | 100 / 97 | 0.0 / 0.7 | 0.0 / 0.0 | 0.0 / 0.0 |
| Nalorakk: boss | tank | 223 / 186 | 68 / 83 | 23 / 7.0 | 7.6 / 0.5 | 2.4 / 0.0 |
| Nalorakk: boss | healer | 223 / 186 | 56 / 73 | 31 / 20 | 8.2 / 8.3 | 2.8 / 2.0 |
| Nalorakk: boss | dps | 668 / 558 | 69 / 68 | 21 / 22 | 8.3 / 7.7 | 2.2 / 1.9 |
| Nalorakk: walk | tank | 0.0 / 0.7 | - / 100 | - / 0.0 | - / 0.0 | - / 0.0 |
| Nalorakk: walk | healer | 0.0 / 0.7 | - / 100 | - / 0.0 | - / 0.0 | - / 0.0 |
| Nalorakk: walk | dps | 0.0 / 2.2 | - / 25 | - / 27 | - / 2.9 | - / 0.0 |
| Loa Speaker Nanea: draw | tank | 0.0 / 22 | - / 92 | - / 3.1 | - / 0.0 | - / 0.0 |
| Loa Speaker Nanea: draw | healer | 0.0 / 22 | - / 90 | - / 7.8 | - / 1.4 | - / 0.2 |
| Loa Speaker Nanea: draw | dps | 0.0 / 67 | - / 86 | - / 7.6 | - / 2.0 | - / 0.4 |
| Nalorakk's pack: draw | tank | 0.0 / 12 | - / 68 | - / 15 | - / 8.0 | - / 1.6 |
| Nalorakk's pack: draw | healer | 0.0 / 12 | - / 100 | - / 0.0 | - / 0.0 | - / 0.0 |
| Nalorakk's pack: draw | dps | 0.0 / 36 | - / 97 | - / 2.9 | - / 1.0 | - / 0.1 |
| Nalorakk's pack: stand | tank | 0.0 / 51 | - / 64 | - / 21 | - / 4.8 | - / 0.9 |
| Nalorakk's pack: stand | healer | 0.0 / 51 | - / 79 | - / 16 | - / 8.1 | - / 1.3 |
| Nalorakk's pack: stand | dps | 0.0 / 153 | - / 75 | - / 17 | - / 5.1 | - / 0.9 |

### Health taken and given, % of a member's health a second of combat

| part | s a key | taken | by the healer | its overheal | by others | healer's share of what is taken |
|---|---|---|---|---|---|---|
| all | 1506 / 1634 | 24 / 17 | 14 / 11 | 6.9 / 11 | 9.8 / 6.0 | 58 / 65 |
| first gather: draw | 21 / 22 | 9.8 / 5.4 | 2.7 / 3.6 | 3.2 / 12 | 7.1 / 1.5 | 28 / 65 |
| first gather: stand | 60 / 62 | 31 / 26 | 16 / 15 | 19 / 20 | 15 / 11 | 52 / 58 |
| first gather: walk | 3.0 / 3.2 | 25 / 13 | 23 / 13 | 6.0 / 21 | 0.0 / 0.3 | 89 / 102 |
| second gather: draw | 7.0 / 11 | 16 / 8.8 | 6.2 / 4.4 | 3.7 / 10 | 9.5 / 4.3 | 38 / 49 |
| second gather: stand | 58 / 23 | 15 / 12 | 9.4 / 7.7 | 7.7 / 11 | 5.9 / 4.3 | 61 / 66 |
| second gather: walk | 0.5 / 2.1 | 0.0 / 0.9 | 0.0 / 5.2 | 12 / 11 | 0.0 / 0.2 | - / 601 |
| third gather: draw | 18 / 32 | 9.4 / 4.4 | 0.8 / 2.7 | 0.4 / 11 | 7.6 / 1.7 | 8.2 / 61 |
| third gather: stand | 93 / 61 | 29 / 26 | 16 / 16 | 6.5 / 13 | 13 / 10.0 | 53 / 59 |
| The Hoardmonger: boss | 135 / 176 | 28 / 24 | 19 / 18 | 8.0 / 11 | 7.9 / 6.2 | 68 / 74 |
| walk to the valley: walk | 1.0 / 2.9 | 0.0 / 4.8 | 110 / 7.6 | 4.2 / 3.0 | 9.1 / 2.0 | - / 157 |
| valley: draw | 57 / 45 | 20 / 11 | 8.9 / 5.5 | 5.2 / 11 | 11 / 5.3 | 45 / 49 |
| valley: stand | 40 / 46 | 30 / 13 | 14 / 7.3 | 9.4 / 14 | 17 / 6.1 | 46 / 56 |
| valley: walk | 1.0 / 3.8 | 0.0 / 5.9 | 0.0 / 4.6 | 5.4 / 4.1 | 0.0 / 0.1 | - / 78 |
| snow field: draw | 40 / 77 | 8.0 / 24 | 2.1 / 12 | 5.1 / 13 | 5.9 / 12 | 26 / 50 |
| snow field: stand | 102 / 107 | 32 / 18 | 11 / 8.8 | 5.2 / 10 | 21 / 9.4 | 35 / 49 |
| snow field: walk | 0.5 / 2.2 | 0.0 / 1.2 | 0.0 / 0.4 | 12 / 6.7 | 0.0 / 1.6 | - / 29 |
| ridge: draw | 15 / 18 | 8.1 / 8.1 | 2.2 / 4.6 | 1.5 / 10 | 5.3 / 2.7 | 27 / 57 |
| ridge: stand | 184 / 170 | 31 / 27 | 18 / 17 | 8.9 / 12 | 13 / 9.1 | 57 / 65 |
| Sentinel of Winter: boss | 146 / 190 | 12 / 7.5 | 8.8 / 5.8 | 7.0 / 8.2 | 3.6 / 1.8 | 71 / 78 |
| walk to the stairs: walk | 0.2 / 0.7 | 0.0 / 0.0 | 0.0 / 0.1 | 65 / 11 | 0.0 / 0.1 | - / - |
| stairs and causeway: draw | 6.5 / 8.3 | 0.0 / 25 | 0.0 / 8.0 | 1.8 / 12 | 0.0 / 1.1 | - / 32 |
| stairs and causeway: stand | 57 / 50 | 35 / 18 | 17 / 12 | 2.6 / 9.3 | 16 / 8.3 | 48 / 67 |
| stairs and causeway: walk | 1.0 / 4.2 | 0.0 / 3.8 | 85 / 2.2 | 19 / 2.2 | 1.1 / 0.4 | - / 57 |
| stairs and causeway 2: draw | 2.8 / 12 | 16 / 24 | 1.3 / 13 | 3.0 / 10 | 5.1 / 8.2 | 7.9 / 56 |
| stairs and causeway 2: stand | 93 / 68 | 43 / 31 | 27 / 20 | 6.7 / 11 | 17 / 12 | 62 / 62 |
| stairs and causeway 2: walk | 1.8 / 3.1 | 0.0 / 3.1 | 1.6 / 9.7 | 7.9 / 6.3 | 0.0 / 0.4 | - / 313 |
| Loa Speaker Nanea: stand | 109 / 33 | 17 / 14 | 13 / 12 | 5.4 / 9.5 | 3.5 / 1.9 | 78 / 88 |
| Loa Speaker Nanea: walk | 0.5 / 19 | 0.0 / 0.0 | 34 / 0.3 | 99 / 0.7 | 0.3 / 0.1 | - / - |
| Nalorakk: boss | 223 / 186 | 20 / 15 | 14 / 12 | 6.2 / 8.8 | 6.1 / 3.6 | 69 / 76 |
| Nalorakk: walk | 0.0 / 0.7 | - / 0.1 | - / 19 | - / 12 | - / 2.8 | - / 15403 |
| Loa Speaker Nanea: draw | 0.0 / 22 | - / 7.3 | - / 5.8 | - / 8.6 | - / 1.1 | - / 80 |
| Nalorakk's pack: draw | 0.0 / 12 | - / 5.0 | - / 2.8 | - / 7.4 | - / 1.6 | - / 55 |
| Nalorakk's pack: stand | 0.0 / 51 | - / 17 | - / 11 | - / 9.6 | - / 6.2 | - / 63 |

### From a hit under 80 % until 95 % again

| part | role | times a key | s, middle | s, 90 % | by the healer % | by itself % | by others % |
|---|---|---|---|---|---|---|---|
| all | tank | 133 / 111 | 1.7 / 1.0 | 9.5 / 3.7 | 15 / 34 | 85 / 66 | 0.0 / 0.2 |
| all | healer | 81 / 87 | 4.4 / 1.9 | 13 / 7.1 | 0.0 / 0.0 | 100 / 100 | 0.3 / 0.5 |
| all | dps | 283 / 237 | 2.9 / 2.2 | 8.9 / 7.2 | 75 / 76 | 25 / 23 | 0.1 / 0.6 |
| first gather: draw | tank | 1.0 / 0.4 | 9.4 / 1.6 | 9.4 / 2.3 | 0.0 / 52 | 100 / 48 | 0.0 / 0.0 |
| first gather: draw | healer | 0.0 / 0.6 | - / 0.5 | - / 2.4 | 0.0 / 0.0 | 0.0 / 100 | 0.0 / 0.0 |
| first gather: draw | dps | 1.0 / 0.8 | 2.6 / 0.7 | 2.6 / 4.2 | 80 / 80 | 20 / 18 | 0.0 / 1.5 |
| first gather: stand | tank | 7.0 / 7.2 | 0.4 / 0.6 | 2.6 / 1.7 | 4.2 / 24 | 96 / 76 | 0.0 / 0.1 |
| first gather: stand | healer | 4.0 / 3.7 | 2.3 / 0.8 | 3.7 / 3.0 | 0.0 / 0.0 | 100 / 100 | 0.0 / 0.2 |
| first gather: stand | dps | 20 / 16 | 1.0 / 0.9 | 3.2 / 3.3 | 67 / 71 | 32 / 29 | 0.2 / 0.3 |
| first gather: walk | dps | 1.0 / 0.6 | 18 / 1.1 | 18 / 21 | 100 / 100 | 0.1 / 0.0 | 0.0 / 0.4 |
| second gather: draw | tank | 1.0 / 1.2 | 5.7 / 0.8 | 5.7 / 5.8 | 40 / 32 | 60 / 68 | 0.0 / 0.4 |
| second gather: draw | healer | 0.0 / 0.1 | - / 0.2 | - / 0.2 | 0.0 / 0.0 | 0.0 / 100 | 0.0 / 0.0 |
| second gather: draw | dps | 0.0 / 0.2 | - / 0.4 | - / 0.6 | 0.0 / 97 | 0.0 / 2.7 | 0.0 / 0.0 |
| second gather: stand | tank | 3.0 / 0.8 | 1.1 / 0.8 | 1.6 / 2.2 | 13 / 33 | 87 / 66 | 0.0 / 1.0 |
| second gather: stand | healer | 2.0 / 1.4 | 7.2 / 1.4 | 12 / 3.9 | 0.0 / 0.0 | 100 / 100 | 0.0 / 0.0 |
| second gather: stand | dps | 12 / 2.4 | 1.8 / 1.8 | 3.8 / 5.1 | 76 / 81 | 24 / 18 | 0.0 / 0.5 |
| third gather: draw | tank | 1.0 / 1.1 | 18 / 0.6 | 18 / 3.5 | 10 / 60 | 90 / 40 | 0.0 / 0.1 |
| third gather: draw | healer | 0.0 / 0.6 | - / 1.6 | - / 10 | 0.0 / 0.0 | 0.0 / 100 | 0.0 / 0.0 |
| third gather: draw | dps | 1.0 / 0.3 | 6.0 / 3.3 | 6.0 / 12 | 66 / 76 | 34 / 21 | 0.0 / 2.6 |
| third gather: stand | tank | 12 / 7.7 | 1.1 / 1.3 | 10 / 3.1 | 7.1 / 35 | 93 / 65 | 0.0 / 0.3 |
| third gather: stand | healer | 4.0 / 5.2 | 8.2 / 2.0 | 16 / 6.6 | 0.0 / 0.0 | 100 / 100 | 0.0 / 0.2 |
| third gather: stand | dps | 23 / 12 | 3.4 / 1.9 | 9.8 / 8.0 | 70 / 73 | 30 / 26 | 0.1 / 0.5 |
| The Hoardmonger: boss | tank | 9.0 / 11 | 7.6 / 2.7 | 22 / 9.3 | 25 / 46 | 75 / 54 | 0.0 / 0.4 |
| The Hoardmonger: boss | healer | 12 / 14 | 3.7 / 2.1 | 12 / 8.8 | 0.0 / 0.0 | 100 / 99 | 0.4 / 0.6 |
| The Hoardmonger: boss | dps | 25 / 40 | 4.5 / 2.8 | 18 / 9.9 | 78 / 78 | 22 / 21 | 0.1 / 0.9 |
| walk to the valley: walk | healer | 0.0 / 0.1 | - / 12 | - / 12 | 0.0 / 0.0 | 0.0 / 100 | 0.0 / 0.0 |
| walk to the valley: walk | dps | 0.0 / 0.1 | - / 2.8 | - / 2.8 | 0.0 / 100 | 0.0 / 0.0 | 0.0 / 0.0 |
| valley: draw | tank | 9.0 / 4.4 | 1.6 / 0.8 | 4.0 / 2.8 | 23 / 32 | 77 / 67 | 0.0 / 0.1 |
| valley: draw | healer | 3.0 / 2.1 | 6.7 / 0.8 | 8.2 / 2.3 | 0.0 / 0.0 | 100 / 100 | 0.0 / 0.0 |
| valley: draw | dps | 2.0 / 1.4 | 9.2 / 1.6 | 15 / 4.3 | 33 / 58 | 67 / 42 | 0.0 / 0.2 |
| valley: stand | tank | 7.0 / 3.4 | 1.1 / 0.7 | 3.6 / 1.5 | 11 / 28 | 89 / 72 | 0.0 / 0.0 |
| valley: stand | healer | 1.0 / 2.2 | 9.6 / 0.9 | 9.6 / 4.0 | 0.0 / 0.0 | 100 / 100 | 0.0 / 0.5 |
| valley: stand | dps | 9.0 / 3.2 | 1.6 / 1.1 | 7.5 / 5.7 | 69 / 75 | 31 / 25 | 0.0 / 0.0 |
| valley: walk | dps | 0.0 / 0.2 | - / 27 | - / 28 | 0.0 / 97 | 0.0 / 0.0 | 0.0 / 3.1 |
| snow field: draw | tank | 3.0 / 14 | 2.4 / 0.8 | 12 / 2.2 | 23 / 34 | 77 / 66 | 0.5 / 0.2 |
| snow field: draw | healer | 0.0 / 2.4 | - / 2.1 | - / 11 | 0.0 / 0.0 | 0.0 / 99 | 0.0 / 0.6 |
| snow field: draw | dps | 2.0 / 9.2 | 2.6 / 1.8 | 3.1 / 6.3 | 75 / 66 | 25 / 33 | 0.0 / 0.7 |
| snow field: stand | tank | 22 / 10 | 1.1 / 0.7 | 1.9 / 2.2 | 9.1 / 23 | 91 / 76 | 0.0 / 0.1 |
| snow field: stand | healer | 6.0 / 4.2 | 3.3 / 1.8 | 19 / 4.8 | 0.0 / 0.0 | 100 / 100 | 0.0 / 0.2 |
| snow field: stand | dps | 16 / 9.0 | 1.7 / 1.6 | 3.6 / 3.8 | 68 / 64 | 32 / 36 | 0.0 / 0.2 |
| snow field: walk | tank | 0.0 / 0.1 | - / 0.5 | - / 0.5 | 0.0 / 9.2 | 0.0 / 91 | 0.0 / 0.0 |
| ridge: draw | tank | 1.0 / 2.2 | 10.0 / 0.9 | 10.0 / 3.1 | 33 / 57 | 67 / 42 | 0.0 / 0.2 |
| ridge: draw | healer | 0.0 / 0.2 | - / 2.7 | - / 3.9 | 0.0 / 0.0 | 0.0 / 100 | 0.0 / 0.0 |
| ridge: draw | dps | 0.0 / 0.2 | - / 2.9 | - / 5.4 | 0.0 / 82 | 0.0 / 10 | 0.0 / 7.7 |
| ridge: stand | tank | 22 / 12 | 1.3 / 1.0 | 2.7 / 3.1 | 16 / 28 | 84 / 72 | 0.0 / 0.1 |
| ridge: stand | healer | 11 / 12 | 5.6 / 2.5 | 9.1 / 7.2 | 0.0 / 0.0 | 100 / 100 | 0.2 / 0.3 |
| ridge: stand | dps | 48 / 35 | 1.9 / 2.2 | 8.2 / 7.2 | 71 / 73 | 28 / 27 | 0.2 / 0.5 |
| Sentinel of Winter: boss | tank | 2.0 / 1.6 | 7.1 / 1.8 | 9.3 / 5.0 | 19 / 26 | 80 / 74 | 0.6 / 0.0 |
| Sentinel of Winter: boss | healer | 6.0 / 6.7 | 5.0 / 1.3 | 14 / 6.4 | 0.0 / 0.0 | 100 / 99 | 0.4 / 0.6 |
| Sentinel of Winter: boss | dps | 16 / 16 | 4.6 / 2.4 | 9.4 / 6.7 | 78 / 84 | 21 / 16 | 0.4 / 0.7 |
| stairs and causeway: draw | tank | 0.0 / 1.4 | - / 2.9 | - / 7.1 | 0.0 / 58 | 0.0 / 42 | 0.0 / 0.0 |
| stairs and causeway: draw | healer | 0.0 / 0.9 | - / 4.5 | - / 8.0 | 0.0 / 0.0 | 0.0 / 98 | 0.0 / 1.9 |
| stairs and causeway: draw | dps | 0.0 / 2.6 | - / 4.4 | - / 7.3 | 0.0 / 84 | 0.0 / 16 | 0.0 / 0.6 |
| stairs and causeway: stand | tank | 7.0 / 5.6 | 4.1 / 0.9 | 13 / 2.6 | 11 / 29 | 89 / 71 | 0.0 / 0.3 |
| stairs and causeway: stand | healer | 2.0 / 1.8 | 16 / 3.6 | 28 / 11 | 0.0 / 0.0 | 100 / 98 | 0.0 / 2.1 |
| stairs and causeway: stand | dps | 17 / 5.4 | 3.2 / 2.0 | 16 / 6.1 | 70 / 74 | 30 / 26 | 0.3 / 0.4 |
| stairs and causeway: walk | dps | 0.0 / 0.3 | - / 16 | - / 19 | 0.0 / 100 | 0.0 / 0.0 | 0.0 / 0.0 |
| stairs and causeway 2: draw | tank | 1.0 / 1.5 | 1.7 / 1.1 | 1.7 / 2.5 | 39 / 33 | 61 / 67 | 0.0 / 0.4 |
| stairs and causeway 2: draw | healer | 0.0 / 1.2 | - / 0.6 | - / 4.2 | 0.0 / 0.0 | 0.0 / 100 | 0.0 / 0.0 |
| stairs and causeway 2: draw | dps | 0.0 / 1.5 | - / 3.1 | - / 4.9 | 0.0 / 70 | 0.0 / 30 | 0.0 / 0.3 |
| stairs and causeway 2: stand | tank | 13 / 8.4 | 1.7 / 1.2 | 9.5 / 4.2 | 20 / 29 | 80 / 71 | 0.0 / 0.1 |
| stairs and causeway 2: stand | healer | 9.0 / 6.9 | 5.5 / 2.1 | 13 / 6.9 | 0.0 / 0.0 | 99 / 100 | 0.5 / 0.0 |
| stairs and causeway 2: stand | dps | 24 / 18 | 4.3 / 2.2 | 10 / 6.9 | 74 / 70 | 26 / 29 | 0.1 / 0.4 |
| stairs and causeway 2: walk | healer | 0.0 / 0.1 | - / 1.4 | - / 1.4 | 0.0 / 0.0 | 0.0 / 100 | 0.0 / 0.0 |
| stairs and causeway 2: walk | dps | 0.0 / 0.1 | - / 0.2 | - / 0.2 | 0.0 / 100 | 0.0 / 0.0 | 0.0 / 0.0 |
| Loa Speaker Nanea: stand | tank | 1.0 / 0.2 | 6.0 / 4.4 | 6.0 / 5.2 | 2.4 / 42 | 98 / 58 | 0.0 / 0.0 |
| Loa Speaker Nanea: stand | healer | 7.0 / 2.4 | 4.4 / 1.2 | 12 / 7.7 | 0.0 / 0.0 | 99 / 100 | 0.9 / 0.3 |
| Loa Speaker Nanea: stand | dps | 21 / 6.5 | 3.2 / 1.8 | 7.3 / 5.1 | 85 / 88 | 15 / 11 | 0.0 / 0.3 |
| Nalorakk: boss | tank | 11 / 5.0 | 2.2 / 1.9 | 13 / 5.2 | 21 / 42 | 79 / 58 | 0.0 / 0.1 |
| Nalorakk: boss | healer | 14 / 11 | 4.4 / 3.0 | 13 / 9.0 | 0.0 / 0.0 | 100 / 99 | 0.3 / 0.9 |
| Nalorakk: boss | dps | 45 / 38 | 2.6 / 3.1 | 6.8 / 7.6 | 79 / 82 | 20 / 17 | 0.1 / 0.6 |
| Loa Speaker Nanea: draw | tank | 0.0 / 0.2 | - / 1.7 | - / 7.2 | 0.0 / 35 | 0.0 / 65 | 0.0 / 0.0 |
| Loa Speaker Nanea: draw | healer | 0.0 / 0.8 | - / 2.4 | - / 7.6 | 0.0 / 0.0 | 0.0 / 99 | 0.0 / 1.0 |
| Loa Speaker Nanea: draw | dps | 0.0 / 2.7 | - / 2.3 | - / 6.7 | 0.0 / 92 | 0.0 / 8.1 | 0.0 / 0.4 |
| Nalorakk's pack: draw | tank | 0.0 / 0.7 | - / 1.1 | - / 16 | 0.0 / 56 | 0.0 / 44 | 0.0 / 0.0 |
| Nalorakk's pack: draw | healer | 0.0 / 0.1 | - / 0.2 | - / 0.2 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| Nalorakk's pack: draw | dps | 0.0 / 0.2 | - / 2.6 | - / 10 | 0.0 / 79 | 0.0 / 18 | 0.0 / 3.4 |
| Nalorakk's pack: stand | tank | 0.0 / 5.8 | - / 1.0 | - / 3.2 | 0.0 / 46 | 0.0 / 54 | 0.0 / 0.2 |
| Nalorakk's pack: stand | healer | 0.0 / 2.5 | - / 3.2 | - / 7.0 | 0.0 / 0.0 | 0.0 / 99 | 0.0 / 0.5 |
| Nalorakk's pack: stand | dps | 0.0 / 7.4 | - / 3.2 | - / 8.3 | 0.0 / 77 | 0.0 / 22 | 0.0 / 0.8 |

### What the healer does, % of the seconds in combat

| part | the party | s a key | heal | damage | other cast | broken cast | nothing, moving | nothing, standing |
|---|---|---|---|---|---|---|---|---|
| all | every second | 1506 / 1634 | 35 / 31 | 40 / 51 | 9.0 / 10 | 0.1 / 0.1 | 5.7 / 4.6 | 10 / 2.9 |
| all | all at 90 and more | 536 / 968 | 19 / 18 | 55 / 63 | 9.9 / 8.8 | 0.0 / 0.1 | 4.8 / 6.2 | 11 / 3.6 |
| all | lowest 70 to 90 | 537 / 442 | 35 / 44 | 40 / 42 | 8.4 / 11 | 0.0 / 0.2 | 5.5 / 2.0 | 11 / 1.4 |
| all | lowest 50 to 70 | 289 / 166 | 50 / 64 | 26 / 18 | 9.2 / 14 | 0.2 / 0.4 | 7.8 / 2.4 | 7.0 / 1.9 |
| all | lowest under 50 | 144 / 59 | 61 / 67 | 18 / 11 | 7.1 / 15 | 0.9 / 0.4 | 5.5 / 3.0 | 7.4 / 3.9 |
| first gather: draw | every second | 21 / 22 | 9.4 / 46 | 0.0 / 4.8 | 12 / 11 | 0.0 / 0.0 | 13 / 34 | 66 / 4.1 |
| first gather: stand | every second | 60 / 62 | 40 / 42 | 45 / 48 | 7.9 / 9.6 | 1.2 / 0.2 | 5.0 / 0.2 | 0.8 / 0.4 |
| first gather: walk | every second | 3.0 / 3.2 | 50 / 26 | 0.0 / 5.1 | 0.0 / 24 | 0.0 / 0.0 | 42 / 34 | 8.3 / 10 |
| second gather: draw | every second | 7.0 / 11 | 36 / 28 | 36 / 38 | 18 / 13 | 0.0 / 0.0 | 11 / 18 | 0.0 / 2.6 |
| second gather: stand | every second | 58 / 23 | 26 / 19 | 60 / 75 | 6.0 / 4.8 | 0.0 / 0.0 | 2.6 / 0.9 | 4.7 / 0.0 |
| second gather: walk | every second | 0.5 / 2.1 | 0.0 / 16 | 0.0 / 8.9 | 0.0 / 5.0 | 0.0 / 0.0 | 0.0 / 46 | 100 / 25 |
| third gather: draw | every second | 18 / 32 | 4.2 / 27 | 0.0 / 31 | 6.9 / 6.9 | 0.0 / 0.2 | 5.6 / 19 | 83 / 15 |
| third gather: stand | every second | 93 / 61 | 47 / 46 | 33 / 40 | 8.4 / 8.7 | 0.0 / 0.2 | 7.5 / 0.5 | 4.6 / 4.6 |
| The Hoardmonger: boss | every second | 135 / 176 | 44 / 44 | 31 / 40 | 14 / 15 | 0.0 / 0.2 | 9.1 / 1.0 | 1.7 / 0.8 |
| walk to the valley: walk | every second | 1.0 / 2.9 | 75 / 12 | 0.0 / 0.0 | 0.0 / 22 | 0.0 / 0.0 | 0.0 / 36 | 25 / 30 |
| valley: draw | every second | 57 / 45 | 28 / 25 | 49 / 49 | 8.3 / 14 | 0.0 / 0.2 | 7.0 / 11 | 7.9 / 1.1 |
| valley: stand | every second | 40 / 46 | 42 / 26 | 51 / 62 | 2.5 / 10 | 0.0 / 0.2 | 1.9 / 0.9 | 1.9 / 0.8 |
| valley: walk | every second | 1.0 / 3.8 | 0.0 / 8.3 | 0.0 / 6.1 | 0.0 / 1.7 | 0.0 / 0.0 | 0.0 / 58 | 100 / 26 |
| snow field: draw | every second | 40 / 77 | 19 / 43 | 34 / 29 | 12 / 14 | 0.0 / 0.2 | 13 / 9.5 | 23 / 4.0 |
| snow field: stand | every second | 102 / 107 | 24 / 20 | 61 / 64 | 8.8 / 11 | 0.0 / 0.2 | 1.2 / 1.8 | 5.4 / 2.9 |
| snow field: walk | every second | 0.5 / 2.2 | 0.0 / 0.0 | 0.0 / 61 | 0.0 / 10 | 0.0 / 0.0 | 0.0 / 14 | 100 / 14 |
| ridge: draw | every second | 15 / 18 | 16 / 38 | 11 / 26 | 13 / 13 | 0.0 / 0.3 | 8.2 / 13 | 51 / 10 |
| ridge: stand | every second | 184 / 170 | 43 / 45 | 26 / 37 | 11 / 10 | 0.0 / 0.1 | 5.4 / 4.5 | 13 / 2.9 |
| Sentinel of Winter: boss | every second | 146 / 190 | 22 / 15 | 57 / 75 | 10 / 10 | 0.5 / 0.0 | 1.9 / 0.1 | 7.9 / 0.4 |
| walk to the stairs: walk | every second | 0.2 / 0.7 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 71 | 100 / 29 |
| stairs and causeway: draw | every second | 6.5 / 8.3 | 0.0 / 56 | 0.0 / 0.0 | 38 / 22 | 0.0 / 0.0 | 3.8 / 20 | 58 / 2.0 |
| stairs and causeway: stand | every second | 57 / 50 | 38 / 25 | 50 / 61 | 3.5 / 13 | 0.0 / 0.1 | 2.6 / 0.3 | 6.1 / 0.5 |
| stairs and causeway: walk | every second | 1.0 / 4.2 | 0.0 / 3.4 | 0.0 / 5.4 | 0.0 / 4.4 | 0.0 / 0.0 | 0.0 / 44 | 100 / 43 |
| stairs and causeway 2: draw | every second | 2.8 / 11 | 18 / 43 | 0.0 / 42 | 45 / 9.3 | 0.0 / 0.5 | 27 / 2.2 | 9.1 / 3.8 |
| stairs and causeway 2: stand | every second | 93 / 68 | 57 / 42 | 30 / 52 | 5.4 / 5.3 | 0.5 / 0.2 | 2.7 / 0.1 | 4.3 / 0.4 |
| stairs and causeway 2: walk | every second | 1.8 / 3.1 | 71 / 4.0 | 0.0 / 4.6 | 0.0 / 14 | 0.0 / 0.0 | 0.0 / 59 | 29 / 19 |
| Loa Speaker Nanea: stand | every second | 109 / 33 | 30 / 28 | 47 / 66 | 8.7 / 5.7 | 0.0 / 0.3 | 7.6 / 0.1 | 6.4 / 0.7 |
| Loa Speaker Nanea: walk | every second | 0.5 / 19 | 0.0 / 2.2 | 0.0 / 2.8 | 0.0 / 2.4 | 0.0 / 0.0 | 0.0 / 49 | 100 / 43 |
| Nalorakk: boss | every second | 223 / 186 | 38 / 33 | 43 / 58 | 7.5 / 7.5 | 0.0 / 0.2 | 7.0 / 0.5 | 4.7 / 1.3 |
| Nalorakk: walk | every second | 0.0 / 0.7 | - / 46 | - / 0.0 | - / 0.0 | - / 0.0 | - / 54 | - / 0.0 |
| Loa Speaker Nanea: draw | every second | 0.0 / 22 | - / 16 | - / 71 | - / 10 | - / 0.4 | - / 1.8 | - / 0.7 |
| Nalorakk's pack: draw | every second | 0.0 / 12 | - / 32 | - / 0.0 | - / 5.0 | - / 0.0 | - / 48 | - / 15 |
| Nalorakk's pack: stand | every second | 0.0 / 51 | - / 32 | - / 56 | - / 8.9 | - / 0.2 | - / 0.6 | - / 2.4 |

### At the begin of each cast in combat

| kind | spell | a minute | lowest member, middle | somebody under 90, % | under 70, % | a member under 90 loses 20 and more in 4 s, % | target's health, middle | target at 90 and more, % |
|---|---|---|---|---|---|---|---|---|
| heal | all | 16 / 15 | 64 / 73 | 92 / 86 | 62 / 45 | 62 / 54 | 68 / 77 | 15 / 17 |
| heal | Word of Glory | 6.7 / 5.5 | 66 / 68 | 94 / 97 | 62 / 54 | 57 / 58 | 66 / 72 | 9.4 / 4.5 |
| heal | Flash of Light | 5.4 / 4.4 | 60 / 74 | 99 / 89 | 68 / 39 | 72 / 53 | 64 / 77 | 8.6 / 13 |
| heal | Holy Light | 1.9 / 3.4 | 66 / 74 | 85 / 81 | 64 / 43 | 71 / 63 | 69 / 80 | 20 / 25 |
| heal | Holy Shock | 1.0 / 1.6 | 68 / 89 | 86 / 52 | 50 / 26 | 61 / 24 | 71 / 95 | 25 / 57 |
| heal | Lay on Hands | 0.0 / 0.2 | - / 39 | - / 95 | - / 91 | - / 84 | - / 39 | - / 6.7 |
| heal | Sacred Weapon | 1.0 / 0.0 | 90 / - | 50 / - | 32 / - | 29 / - | 100 / - | 71 / - |
| heal | Concentrated Silvermoon Health Potion | 0.0 / 0.0 | 5.0 / 80 | 100 / 83 | 100 / 25 | 0.0 / 58 | - / - | - / - |
| damage | all | 19 / 25 | 89 / 100 | 52 / 25 | 16 / 2.7 | 27 / 9.9 | - / - | - / - |
| damage | Shield of the Righteous | 5.7 / 9.8 | 95 / 100 | 44 / 22 | 9.9 / 1.4 | 20 / 8.5 | - / - | - / - |
| damage | Holy Shock | 4.9 / 7.1 | 93 / 100 | 40 / 22 | 10 / 1.8 | 18 / 8.2 | - / - | - / - |
| damage | Judgment | 7.4 / 4.9 | 82 / 98 | 65 / 30 | 24 / 3.3 | 36 / 11 | - / - | - / - |
| damage | Hammer of Wrath | 1.3 / 1.9 | 89 / 97 | 56 / 32 | 22 / 4.7 | 39 / 15 | - / - | - / - |
| damage | Sacred Weapon | 0.0 / 1.0 | - / 92 | - / 43 | - / 15 | - / 20 | - / - | - / - |

### Other casts of the healer in combat, a minute

| spell | log / ours |
|---|---|
| Divine Steed | 0.5 / 1.2 |
| Holy Bulwark | 1.0 / 1.0 |
| Cleanse | 0.9 / 0.8 |
| Divine Protection | 0.4 / 0.8 |
| Avenging Wrath | 0.4 / 0.6 |
| Soulcoiler Ritual Vessel | 0.4 / 0.4 |
| Aura Mastery | 0.1 / 0.3 |
| Blessing of Sacrifice | 0.0 / 0.3 |
| Blessing of Protection | 0.0 / 0.2 |
| Stoneform | 0.0 / 0.2 |
| Divine Shield | 0.1 / 0.2 |
| Light's Potential | 0.1 / 0.1 |
| Hammer of Justice | 0.0 / 0.1 |
| spell 1291791 | 0.0 / 0.1 |
| Snowdrift | 0.3 / 0.0 |
| Defensive Stance | 0.2 / 0.0 |
| Devotion Aura | 0.2 / 0.0 |
| Blessing of Freedom | 0.2 / 0.0 |
| Sheltered | 0.1 / 0.0 |
| Harsh Winds | 0.0 / 0.0 |

### The healer's heals

| spell | heals a minute | % of a member's health a minute | overhealing % |
|---|---|---|---|
| Word of Glory | 8.9 / 7.1 | 199 / 143 | 21 / 28 |
| Flash of Light | 5.5 / 4.4 | 156 / 95 | 32 / 48 |
| Beacon of Light | 78 / 42 | 128 / 95 | 33 / 50 |
| Holy Light | 1.9 / 3.1 | 64 / 74 | 34 / 51 |
| Hammer and Anvil | 52 / 68 | 25 / 26 | 64 / 74 |
| Divine Guidance | 13 / 7.4 | 39 / 23 | 15 / 24 |
| Selfless Healer | 6.7 / 5.9 | 24 / 14 | 26 / 57 |
| Lightforged Blessing | 16 / 39 | 7.5 / 13 | 68 / 81 |
| Rune of Unleashed Fire | 3.4 / 3.7 | 3.3 / 13 | 31 / 23 |
| Brought to Light | 25 / 25 | 16 / 11 | 50 / 61 |
| Lay on Hands | 0.0 / 0.2 | 0.0 / 12 | - / 26 |
| Sacred Weapon | 15 / 13 | 15 / 10 | 49 / 61 |
| Leech | 19 / 14 | 12 / 10 | 0.7 / 6.6 |
| Light of Dawn | 17 / 5.1 | 14 / 9.7 | 56 / 6.6 |
| Holy Shock | 1.0 / 1.7 | 9.5 / 9.9 | 28 / 45 |
| A Just Reward | 0.8 / 1.0 | 9.6 / 9.8 | 19 / 37 |

### Deaths and near deaths

| side | what | a key | health before the first blow, middle | of them under 90 | not from full health | all |
|---|---|---|---|---|---|---|
| log | deaths | 0.00 | - | 0 | 0 | 0 |
| log | under 25 % | 30.0 | 100.0 | 4 | 3 | 30 |
| ours | deaths | 0.58 | 100.0 | 1 | 0 | 7 |
| ours | under 25 % | 9.17 | 100.0 | 5 | 4 | 110 |

### Deaths that full health some seconds before the end would have prevented

| side | 4 s | 2 s | 1 s | 0.3 s | not even then |
|---|---|---|---|---|---|
| log | 0 | 0 | 0 | 0 | 0 |
| ours | 1 | 1 | 2 | 3 | 4 |

### The deaths

| key | s | part | member | health before | lowest from full | blows | over s | lives when full s before | the last blows, % of its health | the healer's casts of the last 8 s |
|---|---|---|---|---|---|---|---|---|---|---|
| zbf am | 1308.0 | stairs and causeway 2: draw | Paladin-Holy | 100.0 | -29.1 | 6 | 1.49 | 0.30 | swing 91, Searing Magma 16, swing 46, Searing Magma 17, Melee 33, Melee 34 |  |
| zbg aa | 705.4 | snow field: draw | Shaman-Elemental | 100.0 | -16.1 | 16 | 11.8 | 4 | Cryo Surge 24, Cryo Surge 19, Rumbling Ward 12, Cryo Surge 20, Cryo Surge 18, Rumbling Ward 11, Cryo Surge 23, Cryo Surge 22 | -8.0 Flash of Light on another, -7.5 Divine Protection on another, -7.0 Holy Bulwark, -6.0 Cleanse, -5.0 Word of Glory on it, -4.1 Flash of Light on another, -3.1 Word of Glory on another, -2.1 Flash of Light on it |
| zbg aa | 732.6 | snow field: draw | Rogue-Subtlety | 78.0 | -45.8 | 16 | 11.6 | 1 | Rumbling Ward 13, Glacial Tomb 22, Rumbling Ward 5, Glacial Tomb 17, Rumbling Ward 7, Glacial Tomb 19, Rumbling Ward 7, Pulverize 89 | -7.2 Word of Glory on another, -6.0 Cleanse, -4.8 Flash of Light on another, -3.8 Divine Steed, -3.6 Holy Light on another, -1.1 Divine Shield on another, -0.1 Soulcoiler Ritual Vessel |
| zbg ae | 953.9 | ridge: stand | Shaman-Elemental | 100.0 | -36.3 | 9 | 10.1 | - | Rumbling Ward 12, Rumbling Ward 8, Glacial Tomb 20, Rumbling Ward 12, Glacial Tomb 20, Rumbling Ward 12, Glacial Tomb 16, Pulverize 123 | -7.4 Holy Light on another, -6.2 Cleanse, -5.0 Holy Light on another, -3.7 Word of Glory on another, -2.5 Holy Light on it, -2.0 Lay on Hands on it, -1.2 Divine Shield on another |
| zbg ai | 835.5 | ridge: draw | Warrior-Arms | 100.0 | -25.2 | 1 | 0.00 | - | swing 125 | -0.0 Divine Steed |
| zbg am | 970.4 | ridge: stand | Shaman-Elemental | 100.0 | -29.9 | 10 | 11.8 | - | Rumbling Ward 10, Glacial Tomb 21, Rumbling Ward 12, Glacial Tomb 21, Rumbling Ward 12, Glacial Tomb 21, Rumbling Ward 12, Pulverize 130 | -7.1 Holy Light on another, -5.7 Holy Light on another, -4.4 Holy Light on another, -3.0 Holy Light on another, -1.7 Word of Glory on another, -0.5 Divine Shield on another |
| zbh aa | 1596.3 | Nalorakk's pack: draw | Paladin-Holy | 100.0 | -5.67 | 1 | 0.00 | - | Arc Lightning 106 |  |


## Shaman-Restoration, log 26218741: how full the healer keeps its party; every cell log / ours over 12 keys

- source: in combat: a blow by or on the party, gaps up to 5 s closed; % of maximum health
- source: a log's health stands between its events, ours is sampled twice a second and at every hit and heal

### Member seconds in combat

| part | role | member s a key | at 99 % and more | under 90 % | under 70 % | under 50 % |
|---|---|---|---|---|---|---|
| all | tank | 1390 / 1589 | 32 / 51 | 47 / 19 | 18 / 3.4 | 4.1 / 0.4 |
| all | healer | 1390 / 1588 | 60 / 67 | 29 / 21 | 12 / 6.3 | 2.8 / 1.4 |
| all | dps | 4165 / 4762 | 66 / 74 | 25 / 17 | 9.2 / 4.8 | 2.7 / 1.0 |
| first gather: draw | tank | 8.2 / 11 | 97 / 85 | 0.0 / 2.8 | 0.0 / 0.0 | 0.0 / 0.0 |
| first gather: draw | healer | 8.2 / 11 | 100 / 92 | 0.0 / 5.2 | 0.0 / 0.9 | 0.0 / 0.4 |
| first gather: draw | dps | 25 / 34 | 96 / 78 | 4.0 / 12 | 0.0 / 2.0 | 0.0 / 0.5 |
| first gather: stand | tank | 89 / 71 | 15 / 33 | 63 / 32 | 24 / 7.9 | 8.4 / 0.9 |
| first gather: stand | healer | 89 / 71 | 51 / 53 | 41 / 33 | 13 / 8.5 | 1.1 / 1.0 |
| first gather: stand | dps | 268 / 213 | 70 / 70 | 24 / 18 | 6.6 / 3.6 | 1.1 / 0.7 |
| first gather: walk | tank | 0.0 / 9.1 | - / 10 | - / 53 | - / 16 | - / 4.8 |
| first gather: walk | healer | 0.0 / 9.1 | - / 90 | - / 9.1 | - / 2.7 | - / 0.7 |
| first gather: walk | dps | 0.0 / 27 | - / 99 | - / 0.5 | - / 0.0 | - / 0.0 |
| second gather: draw | tank | 0.0 / 21 | - / 41 | - / 20 | - / 1.8 | - / 0.0 |
| second gather: draw | healer | 0.0 / 21 | - / 70 | - / 21 | - / 3.1 | - / 0.1 |
| second gather: draw | dps | 0.0 / 63 | - / 76 | - / 17 | - / 3.2 | - / 0.6 |
| second gather: stand | tank | 79 / 70 | 15 / 34 | 56 / 25 | 22 / 4.8 | 6.3 / 0.7 |
| second gather: stand | healer | 79 / 70 | 62 / 61 | 35 / 27 | 14 / 6.9 | 4.4 / 2.0 |
| second gather: stand | dps | 233 / 210 | 52 / 70 | 40 / 21 | 15 / 4.9 | 3.8 / 1.0 |
| second gather: walk | tank | 12 / 58 | 68 / 61 | 4.0 / 6.9 | 0.0 / 0.1 | 0.0 / 0.0 |
| second gather: walk | healer | 12 / 58 | 100 / 91 | 0.0 / 3.9 | 0.0 / 1.1 | 0.0 / 0.0 |
| second gather: walk | dps | 38 / 173 | 87 / 95 | 11 / 2.1 | 0.0 / 0.3 | 0.0 / 0.0 |
| third gather: draw | tank | 34 / 37 | 17 / 54 | 49 / 13 | 26 / 1.6 | 10 / 0.0 |
| third gather: draw | healer | 34 / 37 | 88 / 89 | 0.7 / 4.2 | 0.0 / 0.9 | 0.0 / 0.0 |
| third gather: draw | dps | 104 / 111 | 98 / 87 | 1.2 / 7.7 | 0.0 / 1.2 | 0.0 / 0.5 |
| third gather: stand | tank | 60 / 57 | 7.4 / 36 | 67 / 25 | 23 / 5.9 | 4.5 / 0.5 |
| third gather: stand | healer | 60 / 57 | 44 / 61 | 50 / 27 | 32 / 12 | 2.9 / 2.9 |
| third gather: stand | dps | 182 / 171 | 56 / 66 | 24 / 21 | 4.3 / 7.8 | 0.4 / 1.8 |
| The Hoardmonger: boss | tank | 146 / 166 | 35 / 43 | 45 / 26 | 12 / 3.9 | 1.4 / 0.3 |
| The Hoardmonger: boss | healer | 146 / 166 | 46 / 50 | 34 / 37 | 12 / 18 | 2.2 / 5.0 |
| The Hoardmonger: boss | dps | 436 / 498 | 53 / 54 | 37 / 34 | 15 / 14 | 3.2 / 2.6 |
| walk to the valley: walk | tank | 1.2 / 8.0 | 80 / 44 | 20 / 15 | 0.0 / 8.1 | 0.0 / 0.0 |
| walk to the valley: walk | healer | 1.2 / 8.0 | 0.0 / 59 | 100 / 32 | 100 / 2.9 | 0.0 / 0.3 |
| walk to the valley: walk | dps | 3.8 / 24 | 0.0 / 72 | 67 / 18 | 33 / 6.0 | 33 / 1.7 |
| valley: draw | tank | 13 / 2.4 | 1.9 / 59 | 92 / 7.1 | 85 / 0.0 | 51 / 0.0 |
| valley: draw | healer | 13 / 2.4 | 0.0 / 97 | 100 / 0.9 | 100 / 0.0 | 0.0 / 0.0 |
| valley: draw | dps | 40 / 7.1 | 16 / 84 | 77 / 15 | 39 / 0.0 | 21 / 0.0 |
| valley: stand | tank | 90 / 102 | 10 / 33 | 70 / 31 | 32 / 6.8 | 8.0 / 0.8 |
| valley: stand | healer | 90 / 103 | 69 / 69 | 25 / 17 | 8.9 / 3.0 | 0.6 / 0.3 |
| valley: stand | dps | 271 / 308 | 72 / 83 | 21 / 8.4 | 3.4 / 0.6 | 0.0 / 0.2 |
| valley: walk | tank | 1.8 / 8.6 | 86 / 50 | 0.0 / 17 | 0.0 / 0.0 | 0.0 / 0.0 |
| valley: walk | healer | 1.8 / 8.6 | 100 / 71 | 0.0 / 24 | 0.0 / 7.7 | 0.0 / 0.7 |
| valley: walk | dps | 5.2 / 25 | 100 / 89 | 0.0 / 8.8 | 0.0 / 2.3 | 0.0 / 1.0 |
| snow field: draw | tank | 31 / 45 | 43 / 38 | 11 / 30 | 2.4 / 9.0 | 0.0 / 1.2 |
| snow field: draw | healer | 31 / 45 | 38 / 83 | 41 / 7.1 | 14 / 0.6 | 0.0 / 0.0 |
| snow field: draw | dps | 94 / 135 | 55 / 85 | 30 / 8.3 | 15 / 1.5 | 3.2 / 0.2 |
| snow field: stand | tank | 90 / 101 | 19 / 40 | 57 / 23 | 16 / 3.8 | 2.5 / 0.2 |
| snow field: stand | healer | 90 / 101 | 55 / 63 | 21 / 7.9 | 1.4 / 0.1 | 0.0 / 0.0 |
| snow field: stand | dps | 271 / 304 | 67 / 71 | 13 / 9.6 | 2.4 / 0.3 | 0.6 / 0.0 |
| snow field: walk | tank | 0.8 / 5.1 | 100 / 85 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| snow field: walk | healer | 0.8 / 5.1 | 100 / 100 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| snow field: walk | dps | 2.2 / 15 | 100 / 100 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| ridge: draw | tank | 12 / 57 | 12 / 42 | 88 / 26 | 14 / 5.2 | 0.0 / 0.9 |
| ridge: draw | healer | 12 / 57 | 100 / 77 | 0.0 / 12 | 0.0 / 1.5 | 0.0 / 0.4 |
| ridge: draw | dps | 38 / 172 | 100 / 80 | 0.0 / 10 | 0.0 / 1.6 | 0.0 / 0.0 |
| ridge: stand | tank | 111 / 129 | 20 / 41 | 60 / 22 | 26 / 4.1 | 6.1 / 0.8 |
| ridge: stand | healer | 111 / 128 | 46 / 53 | 32 / 25 | 8.1 / 4.7 | 3.6 / 1.0 |
| ridge: stand | dps | 333 / 384 | 60 / 59 | 23 / 24 | 4.5 / 4.7 | 1.1 / 1.1 |
| Sentinel of Winter: boss | tank | 181 / 205 | 37 / 71 | 36 / 7.4 | 8.7 / 0.1 | 0.1 / 0.0 |
| Sentinel of Winter: boss | healer | 181 / 205 | 79 / 70 | 14 / 20 | 2.6 / 3.6 | 0.0 / 0.2 |
| Sentinel of Winter: boss | dps | 543 / 616 | 77 / 82 | 15 / 11 | 3.2 / 2.4 | 0.3 / 0.2 |
| walk to the stairs: walk | tank | 0.5 / 22 | 100 / 61 | 0.0 / 13 | 0.0 / 0.1 | 0.0 / 0.0 |
| walk to the stairs: walk | healer | 0.5 / 22 | 100 / 77 | 0.0 / 17 | 0.0 / 3.8 | 0.0 / 0.2 |
| walk to the stairs: walk | dps | 1.5 / 68 | 100 / 84 | 0.0 / 12 | 0.0 / 2.9 | 0.0 / 0.0 |
| stairs and causeway 2: draw | tank | 3.2 / 6.6 | 0.0 / 22 | 100 / 44 | 38 / 6.6 | 0.0 / 0.0 |
| stairs and causeway 2: draw | healer | 3.2 / 6.6 | 100 / 89 | 0.0 / 4.4 | 0.0 / 0.3 | 0.0 / 0.0 |
| stairs and causeway 2: draw | dps | 9.8 / 20 | 100 / 90 | 0.0 / 6.4 | 0.0 / 1.6 | 0.0 / 0.3 |
| stairs and causeway 2: stand | tank | 84 / 70 | 7.4 / 32 | 78 / 35 | 33 / 8.2 | 6.8 / 0.7 |
| stairs and causeway 2: stand | healer | 84 / 70 | 39 / 59 | 42 / 30 | 14 / 12 | 3.8 / 2.7 |
| stairs and causeway 2: stand | dps | 254 / 211 | 55 / 68 | 39 / 22 | 17 / 7.3 | 4.9 / 1.2 |
| stairs and causeway 2: walk | tank | 3.5 / 1.2 | 36 / 98 | 64 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| stairs and causeway 2: walk | healer | 3.5 / 1.2 | 100 / 100 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| stairs and causeway 2: walk | dps | 10 / 3.8 | 100 / 100 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| Loa Speaker Nanea: stand | tank | 16 / 20 | 13 / 75 | 48 / 8.2 | 8.1 / 0.1 | 0.0 / 0.0 |
| Loa Speaker Nanea: stand | healer | 16 / 20 | 6.5 / 56 | 92 / 31 | 60 / 16 | 42 / 1.9 |
| Loa Speaker Nanea: stand | dps | 46 / 60 | 15 / 62 | 84 / 29 | 60 / 13 | 32 / 3.0 |
| Loa Speaker Nanea: walk | tank | 0.8 / 11 | 100 / 99 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| Loa Speaker Nanea: walk | healer | 0.8 / 11 | 100 / 64 | 0.0 / 27 | 0.0 / 1.9 | 0.0 / 0.0 |
| Loa Speaker Nanea: walk | dps | 2.2 / 33 | 67 / 89 | 33 / 4.3 | 0.0 / 0.1 | 0.0 / 0.0 |
| Nalorakk: boss | tank | 94 / 78 | 50 / 71 | 34 / 12 | 19 / 0.6 | 3.2 / 0.0 |
| Nalorakk: boss | healer | 94 / 78 | 55 / 70 | 38 / 23 | 14 / 8.6 | 8.3 / 2.4 |
| Nalorakk: boss | dps | 280 / 232 | 59 / 65 | 33 / 25 | 17 / 9.5 | 7.1 / 2.5 |
| ridge: walk | tank | 25 / 27 | 80 / 61 | 2.0 / 9.5 | 0.0 / 1.8 | 0.0 / 0.1 |
| ridge: walk | healer | 25 / 27 | 100 / 94 | 0.0 / 2.9 | 0.0 / 0.1 | 0.0 / 0.0 |
| ridge: walk | dps | 74 / 82 | 100 / 92 | 0.0 / 3.4 | 0.0 / 0.1 | 0.0 / 0.0 |
| Loa Speaker Nanea: draw | tank | 81 / 25 | 87 / 93 | 1.2 / 1.3 | 0.0 / 0.0 | 0.0 / 0.0 |
| Loa Speaker Nanea: draw | healer | 81 / 25 | 65 / 82 | 29 / 15 | 21 / 3.2 | 5.0 / 1.4 |
| Loa Speaker Nanea: draw | dps | 242 / 75 | 73 / 81 | 22 / 15 | 12 / 5.1 | 3.8 / 1.4 |
| Nalorakk's pack: draw | tank | 120 / 11 | 46 / 81 | 33 / 16 | 12 / 0.0 | 4.0 / 0.0 |
| Nalorakk's pack: draw | healer | 120 / 11 | 75 / 95 | 17 / 0.0 | 9.6 / 0.0 | 2.9 / 0.0 |
| Nalorakk's pack: draw | dps | 359 / 34 | 72 / 92 | 20 / 1.4 | 8.6 / 0.0 | 2.2 / 0.0 |
| Nalorakk's pack: stand | tank | 0.0 / 107 | - / 57 | - / 12 | - / 0.8 | - / 0.0 |
| Nalorakk's pack: stand | healer | 0.0 / 107 | - / 74 | - / 19 | - / 7.4 | - / 2.3 |
| Nalorakk's pack: stand | dps | 0.0 / 322 | - / 76 | - / 17 | - / 6.5 | - / 1.4 |

### Health taken and given, % of a member's health a second of combat

| part | s a key | taken | by the healer | its overheal | by others | healer's share of what is taken |
|---|---|---|---|---|---|---|
| all | 1390 / 1590 | 33 / 23 | 16 / 12 | 7.3 / 11 | 16 / 12 | 48 / 51 |
| first gather: draw | 8.2 / 11 | 3.2 / 9.8 | 0.1 / 6.2 | 0.0 / 6.9 | 0.4 / 3.5 | 3.2 / 64 |
| first gather: stand | 89 / 71 | 52 / 44 | 22 / 18 | 9.1 / 12 | 28 / 26 | 43 / 42 |
| first gather: walk | 0.0 / 9.1 | - / 7.3 | - / 5.0 | - / 5.2 | - / 2.0 | - / 68 |
| second gather: draw | 0.0 / 21 | - / 22 | - / 12 | - / 7.0 | - / 9.7 | - / 53 |
| second gather: stand | 79 / 70 | 51 / 34 | 27 / 17 | 8.4 / 12 | 23 / 18 | 53 / 50 |
| second gather: walk | 12 / 58 | 8.1 / 6.9 | 2.6 / 3.7 | 12 / 12 | 4.3 / 3.6 | 32 / 54 |
| third gather: draw | 34 / 37 | 9.5 / 12 | 1.8 / 5.4 | 1.4 / 8.8 | 7.2 / 6.5 | 20 / 46 |
| third gather: stand | 60 / 57 | 48 / 35 | 24 / 16 | 5.7 / 11 | 21 / 18 | 51 / 47 |
| The Hoardmonger: boss | 146 / 166 | 31 / 29 | 18 / 18 | 5.9 / 9.4 | 12 / 11 | 59 / 61 |
| walk to the valley: walk | 1.2 / 8.0 | 17 / 2.6 | 18 / 5.2 | 3.6 / 6.8 | 84 / 2.3 | 105 / 197 |
| valley: draw | 13 / 2.4 | 26 / 5.9 | 0.4 / 2.0 | 0.0 / 5.6 | 29 / 1.8 | 1.6 / 34 |
| valley: stand | 90 / 103 | 39 / 29 | 17 / 13 | 9.1 / 12 | 21 / 17 | 44 / 43 |
| valley: walk | 1.8 / 8.6 | 8.2 / 13 | 1.3 / 9.1 | 9.0 / 9.7 | 6.9 / 3.3 | 16 / 68 |
| snow field: draw | 31 / 45 | 27 / 18 | 11 / 7.4 | 3.4 / 8.0 | 15 / 9.6 | 41 / 42 |
| snow field: stand | 90 / 101 | 48 / 28 | 17 / 11 | 12 / 13 | 29 / 17 | 35 / 41 |
| snow field: walk | 0.8 / 5.1 | 0.3 / 1.1 | 0.2 / 0.7 | 52 / 13 | 0.1 / 0.2 | 66 / 65 |
| ridge: draw | 12 / 57 | 7.5 / 19 | 0.6 / 8.3 | 0.1 / 9.7 | 3.1 / 11 | 8.3 / 43 |
| ridge: stand | 111 / 129 | 43 / 30 | 19 / 14 | 8.2 / 9.2 | 23 / 15 | 44 / 47 |
| Sentinel of Winter: boss | 181 / 205 | 18 / 14 | 7.2 / 8.4 | 4.8 / 12 | 10.0 / 6.0 | 40 / 59 |
| walk to the stairs: walk | 0.5 / 22 | 14 / 11 | 170 / 6.6 | 140 / 9.4 | 88 / 4.6 | 1233 / 61 |
| stairs and causeway 2: draw | 3.2 / 6.6 | 20 / 23 | 3.4 / 6.9 | 0.0 / 7.3 | 5.3 / 12 | 17 / 31 |
| stairs and causeway 2: stand | 84 / 70 | 51 / 34 | 22 / 16 | 5.4 / 11 | 30 / 20 | 43 / 47 |
| stairs and causeway 2: walk | 3.5 / 1.2 | 1.0 / 0.9 | 2.9 / 0.3 | 3.0 / 24 | 1.3 / 0.4 | 273 / 35 |
| Loa Speaker Nanea: stand | 16 / 20 | 59 / 19 | 41 / 15 | 0.7 / 9.5 | 11 / 6.1 | 69 / 80 |
| Loa Speaker Nanea: walk | 0.8 / 11 | 1.1 / 0.1 | 105 / 1.5 | 104 / 2.9 | 11 / 0.4 | 9628 / 2214 |
| Nalorakk: boss | 94 / 78 | 25 / 20 | 15 / 14 | 8.3 / 13 | 11 / 6.7 | 59 / 68 |
| ridge: walk | 25 / 27 | 1.2 / 3.1 | 0.5 / 2.3 | 1.8 / 6.2 | 0.5 / 1.9 | 39 / 73 |
| Loa Speaker Nanea: draw | 81 / 25 | 18 / 13 | 14 / 8.0 | 11 / 14 | 3.6 / 3.4 | 81 / 61 |
| Nalorakk's pack: draw | 120 / 11 | 23 / 0.7 | 13 / 0.7 | 9.3 / 4.2 | 10 / 0.2 | 56 / 97 |
| Nalorakk's pack: stand | 0.0 / 107 | - / 21 | - / 12 | - / 15 | - / 10.0 | - / 57 |

### From a hit under 80 % until 95 % again

| part | role | times a key | s, middle | s, 90 % | by the healer % | by itself % | by others % |
|---|---|---|---|---|---|---|---|
| all | tank | 179 / 141 | 2.0 / 0.9 | 7.9 / 3.9 | 30 / 31 | 69 / 68 | 1.3 / 1.5 |
| all | healer | 74 / 80 | 4.0 / 2.5 | 10 / 8.2 | 0.0 / 0.0 | 91 / 88 | 8.7 / 12 |
| all | dps | 263 / 232 | 3.1 / 2.1 | 8.4 / 6.8 | 59 / 58 | 30 / 32 | 11 / 11 |
| first gather: draw | healer | 0.0 / 0.2 | - / 2.4 | - / 4.8 | 0.0 / 0.0 | 0.0 / 86 | 0.0 / 14 |
| first gather: draw | dps | 1.0 / 2.1 | 6.3 / 2.4 | 6.3 / 4.1 | 34 / 67 | 63 / 20 | 2.9 / 12 |
| first gather: stand | tank | 23 / 16 | 1.6 / 0.6 | 5.3 / 3.1 | 28 / 25 | 71 / 74 | 0.8 / 1.0 |
| first gather: stand | healer | 7.0 / 5.6 | 2.5 / 2.2 | 11 / 8.4 | 0.0 / 0.0 | 97 / 86 | 3.2 / 14 |
| first gather: stand | dps | 26 / 17 | 1.1 / 1.0 | 4.2 / 4.7 | 53 / 49 | 37 / 42 | 11 / 9.2 |
| first gather: walk | tank | 0.0 / 0.6 | - / 10 | - / 17 | 0.0 / 63 | 0.0 / 37 | 0.0 / 0.2 |
| first gather: walk | healer | 0.0 / 0.1 | - / 8.7 | - / 8.7 | 0.0 / 0.0 | 0.0 / 100 | 0.0 / 0.0 |
| first gather: walk | dps | 0.0 / 0.1 | - / 6.0 | - / 6.0 | 0.0 / 100 | 0.0 / 0.0 | 0.0 / 0.0 |
| second gather: draw | tank | 0.0 / 1.0 | - / 1.1 | - / 6.6 | 0.0 / 29 | 0.0 / 70 | 0.0 / 1.6 |
| second gather: draw | healer | 0.0 / 1.1 | - / 3.1 | - / 6.3 | 0.0 / 0.0 | 0.0 / 89 | 0.0 / 11 |
| second gather: draw | dps | 0.0 / 3.4 | - / 1.5 | - / 5.0 | 0.0 / 61 | 0.0 / 31 | 0.0 / 8.5 |
| second gather: stand | tank | 19 / 9.2 | 1.4 / 0.7 | 3.7 / 3.1 | 30 / 28 | 70 / 69 | 0.0 / 3.0 |
| second gather: stand | healer | 5.0 / 4.8 | 3.2 / 1.7 | 13 / 8.0 | 0.0 / 0.0 | 99 / 87 | 1.2 / 13 |
| second gather: stand | dps | 23 / 14 | 2.8 / 1.5 | 8.9 / 5.0 | 64 / 54 | 29 / 37 | 7.2 / 9.0 |
| second gather: walk | tank | 0.0 / 1.0 | - / 1.2 | - / 3.8 | 0.0 / 38 | 0.0 / 59 | 0.0 / 3.0 |
| second gather: walk | healer | 0.0 / 0.7 | - / 1.8 | - / 6.7 | 0.0 / 0.0 | 0.0 / 91 | 0.0 / 8.9 |
| second gather: walk | dps | 1.0 / 2.3 | 1.3 / 1.2 | 1.3 / 3.0 | 21 / 68 | 61 / 18 | 18 / 14 |
| third gather: draw | tank | 1.0 / 1.8 | 12 / 0.8 | 12 / 2.3 | 8.0 / 35 | 92 / 65 | 0.0 / 0.4 |
| third gather: draw | healer | 0.0 / 0.8 | - / 2.2 | - / 4.7 | 0.0 / 0.0 | 0.0 / 85 | 0.0 / 15 |
| third gather: draw | dps | 1.0 / 3.2 | 2.1 / 2.0 | 2.1 / 6.8 | 6.9 / 65 | 59 / 23 | 34 / 12 |
| third gather: stand | tank | 11 / 6.7 | 1.5 / 1.0 | 7.3 / 4.5 | 36 / 29 | 64 / 70 | 0.0 / 1.6 |
| third gather: stand | healer | 5.0 / 3.7 | 5.7 / 2.4 | 15 / 12 | 0.0 / 0.0 | 99 / 83 | 0.6 / 17 |
| third gather: stand | dps | 16 / 9.2 | 3.0 / 2.5 | 5.0 / 8.2 | 61 / 54 | 31 / 33 | 7.9 / 13 |
| The Hoardmonger: boss | tank | 11 / 11 | 5.5 / 1.5 | 10 / 7.9 | 39 / 42 | 55 / 57 | 5.8 / 1.1 |
| The Hoardmonger: boss | healer | 8.0 / 11 | 3.1 / 4.0 | 20 / 14 | 0.0 / 0.0 | 90 / 91 | 10 / 8.8 |
| The Hoardmonger: boss | dps | 28 / 31 | 4.0 / 3.5 | 15 / 14 | 65 / 59 | 21 / 31 | 14 / 11 |
| walk to the valley: walk | tank | 1.0 / 0.1 | 12 / 7.3 | 12 / 7.3 | 5.2 / 95 | 73 / 4.6 | 21 / 0.0 |
| valley: draw | dps | 2.0 / 0.2 | 7.1 / 6.0 | 9.0 / 6.0 | 5.5 / 0.0 | 62 / 0.0 | 32 / 0.0 |
| valley: stand | tank | 14 / 21 | 3.5 / 0.7 | 7.7 / 3.1 | 36 / 30 | 63 / 69 | 0.8 / 1.6 |
| valley: stand | healer | 4.0 / 5.4 | 4.1 / 1.6 | 5.5 / 4.6 | 0.0 / 0.0 | 100 / 90 | 0.2 / 10 |
| valley: stand | dps | 17 / 14 | 1.6 / 1.0 | 6.1 / 2.6 | 55 / 60 | 35 / 33 | 10 / 7.0 |
| valley: walk | tank | 0.0 / 0.1 | - / 18 | - / 18 | 0.0 / 17 | 0.0 / 83 | 0.0 / 0.0 |
| valley: walk | healer | 0.0 / 0.3 | - / 13 | - / 31 | 0.0 / 0.0 | 0.0 / 94 | 0.0 / 6.3 |
| valley: walk | dps | 0.0 / 0.5 | - / 4.0 | - / 23 | 0.0 / 83 | 0.0 / 13 | 0.0 / 4.6 |
| snow field: draw | tank | 1.0 / 4.8 | 3.1 / 1.5 | 3.1 / 5.1 | 19 / 37 | 81 / 61 | 0.0 / 1.5 |
| snow field: draw | healer | 1.0 / 0.9 | 9.2 / 2.3 | 9.2 / 4.3 | 0.0 / 0.0 | 77 / 83 | 23 / 17 |
| snow field: draw | dps | 3.0 / 3.3 | 9.2 / 2.8 | 10.0 / 6.1 | 41 / 56 | 49 / 32 | 9.4 / 11 |
| snow field: stand | tank | 33 / 17 | 0.8 / 0.7 | 2.6 / 2.2 | 28 / 24 | 71 / 75 | 1.3 / 1.6 |
| snow field: stand | healer | 6.0 / 2.1 | 2.4 / 1.7 | 4.5 / 3.4 | 0.0 / 0.0 | 87 / 82 | 13 / 18 |
| snow field: stand | dps | 10 / 7.7 | 1.5 / 1.4 | 8.2 / 2.6 | 50 / 50 | 44 / 34 | 6.7 / 16 |
| ridge: draw | tank | 1.0 / 4.8 | 17 / 1.3 | 17 / 7.3 | 26 / 30 | 74 / 66 | 0.0 / 4.0 |
| ridge: draw | healer | 0.0 / 1.7 | - / 2.0 | - / 12 | 0.0 / 0.0 | 0.0 / 91 | 0.0 / 9.2 |
| ridge: draw | dps | 0.0 / 5.2 | - / 2.1 | - / 4.6 | 0.0 / 44 | 0.0 / 41 | 0.0 / 15 |
| ridge: stand | tank | 19 / 12 | 2.5 / 0.9 | 5.6 / 3.7 | 25 / 26 | 75 / 73 | 0.0 / 0.7 |
| ridge: stand | healer | 9.0 / 5.5 | 1.1 / 2.8 | 7.4 / 13 | 0.0 / 0.0 | 90 / 87 | 9.6 / 13 |
| ridge: stand | dps | 23 / 25 | 1.4 / 1.7 | 4.5 / 7.1 | 58 / 55 | 30 / 33 | 12 / 12 |
| Sentinel of Winter: boss | tank | 13 / 6.6 | 3.3 / 1.0 | 9.7 / 2.8 | 31 / 35 | 69 / 64 | 0.0 / 1.7 |
| Sentinel of Winter: boss | healer | 6.0 / 15 | 4.8 / 1.6 | 8.1 / 5.8 | 0.0 / 0.0 | 69 / 89 | 31 / 11 |
| Sentinel of Winter: boss | dps | 24 / 23 | 3.7 / 2.0 | 9.1 / 6.2 | 51 / 60 | 32 / 28 | 16 / 12 |
| walk to the stairs: walk | tank | 0.0 / 0.5 | - / 5.3 | - / 22 | 0.0 / 37 | 0.0 / 50 | 0.0 / 14 |
| walk to the stairs: walk | healer | 0.0 / 0.6 | - / 6.3 | - / 14 | 0.0 / 0.0 | 0.0 / 77 | 0.0 / 23 |
| walk to the stairs: walk | dps | 0.0 / 1.8 | - / 4.6 | - / 6.4 | 0.0 / 60 | 0.0 / 25 | 0.0 / 15 |
| stairs and causeway 2: draw | tank | 1.0 / 1.2 | 8.1 / 0.9 | 8.1 / 4.6 | 48 / 40 | 52 / 58 | 0.0 / 2.0 |
| stairs and causeway 2: draw | healer | 0.0 / 0.1 | - / 0.8 | - / 0.8 | 0.0 / 0.0 | 0.0 / 46 | 0.0 / 54 |
| stairs and causeway 2: draw | dps | 0.0 / 0.8 | - / 1.8 | - / 8.1 | 0.0 / 50 | 0.0 / 25 | 0.0 / 25 |
| stairs and causeway 2: stand | tank | 17 / 11 | 2.5 / 0.7 | 9.9 / 3.4 | 24 / 33 | 73 / 66 | 2.7 / 0.4 |
| stairs and causeway 2: stand | healer | 5.0 / 4.5 | 5.4 / 2.7 | 16 / 8.5 | 0.0 / 0.0 | 84 / 82 | 16 / 18 |
| stairs and causeway 2: stand | dps | 21 / 13 | 4.8 / 2.8 | 9.1 / 6.2 | 53 / 47 | 36 / 42 | 11 / 11 |
| Loa Speaker Nanea: stand | tank | 1.0 / 0.2 | 7.9 / 2.3 | 7.9 / 2.8 | 39 / 63 | 61 / 37 | 0.0 / 0.0 |
| Loa Speaker Nanea: stand | healer | 1.0 / 1.6 | 16 / 3.3 | 16 / 8.5 | 0.0 / 0.0 | 100 / 93 | 0.5 / 6.7 |
| Loa Speaker Nanea: stand | dps | 5.0 / 4.1 | 6.6 / 3.2 | 37 / 9.0 | 78 / 69 | 17 / 22 | 5.0 / 9.2 |
| Nalorakk: boss | tank | 3.0 / 3.7 | 5.1 / 1.1 | 9.1 / 4.4 | 37 / 38 | 63 / 58 | 0.0 / 3.5 |
| Nalorakk: boss | healer | 7.0 / 4.5 | 3.6 / 3.8 | 10 / 7.5 | 0.0 / 0.0 | 83 / 93 | 17 / 6.8 |
| Nalorakk: boss | dps | 23 / 19 | 3.8 / 2.9 | 9.0 / 5.8 | 62 / 70 | 23 / 23 | 15 / 6.7 |
| ridge: walk | tank | 0.0 / 0.4 | - / 1.0 | - / 6.7 | 0.0 / 31 | 0.0 / 69 | 0.0 / 0.1 |
| ridge: walk | healer | 0.0 / 0.2 | - / 1.6 | - / 1.9 | 0.0 / 0.0 | 0.0 / 96 | 0.0 / 3.8 |
| ridge: walk | dps | 0.0 / 0.1 | - / 1.9 | - / 1.9 | 0.0 / 70 | 0.0 / 12 | 0.0 / 18 |
| Loa Speaker Nanea: draw | tank | 0.0 / 0.1 | - / 2.8 | - / 2.8 | 0.0 / 53 | 0.0 / 47 | 0.0 / 0.0 |
| Loa Speaker Nanea: draw | healer | 5.0 / 1.3 | 4.9 / 2.7 | 7.9 / 10 | 0.0 / 0.0 | 99 / 94 | 1.4 / 5.6 |
| Loa Speaker Nanea: draw | dps | 15 / 4.7 | 4.2 / 2.9 | 7.1 / 6.6 | 78 / 69 | 16 / 23 | 6.0 / 7.6 |
| Nalorakk's pack: draw | tank | 10 / 0.1 | 3.0 / 13 | 17 / 13 | 36 / 79 | 63 / 21 | 0.5 / 0.0 |
| Nalorakk's pack: draw | healer | 5.0 / 0.0 | 3.5 / - | 5.1 / - | 0.0 / 0.0 | 93 / 0.0 | 7.3 / 0.0 |
| Nalorakk's pack: draw | dps | 24 / 0.0 | 2.6 / - | 5.3 / - | 60 / 0.0 | 30 / 0.0 | 11 / 0.0 |
| Nalorakk's pack: stand | tank | 0.0 / 8.5 | - / 0.4 | - / 2.5 | 0.0 / 32 | 0.0 / 66 | 0.0 / 1.4 |
| Nalorakk's pack: stand | healer | 0.0 / 5.8 | - / 3.5 | - / 8.0 | 0.0 / 0.0 | 0.0 / 85 | 0.0 / 15 |
| Nalorakk's pack: stand | dps | 0.0 / 19 | - / 3.0 | - / 6.0 | 0.0 / 60 | 0.0 / 29 | 0.0 / 11 |

### What the healer does, % of the seconds in combat

| part | the party | s a key | heal | damage | other cast | broken cast | nothing, moving | nothing, standing |
|---|---|---|---|---|---|---|---|---|
| all | every second | 1390 / 1588 | 43 / 50 | 21 / 19 | 13 / 12 | 2.1 / 1.6 | 6.6 / 8.5 | 14 / 8.2 |
| all | all at 90 and more | 434 / 902 | 29 / 40 | 30 / 27 | 13 / 11 | 1.7 / 1.4 | 7.6 / 9.6 | 18 / 9.8 |
| all | lowest 70 to 90 | 472 / 461 | 44 / 60 | 23 / 12 | 12 / 13 | 2.6 / 1.4 | 5.3 / 7.9 | 13 / 6.2 |
| all | lowest 50 to 70 | 333 / 170 | 54 / 71 | 13 / 2.7 | 14 / 13 | 2.3 / 2.5 | 7.9 / 5.3 | 9.0 / 5.8 |
| all | lowest under 50 | 151 / 56 | 57 / 69 | 4.6 / 0.3 | 14 / 16 | 1.5 / 3.2 | 4.6 / 5.6 | 19 / 6.2 |
| first gather: draw | every second | 8.2 / 11 | 0.0 / 44 | 0.0 / 2.8 | 45 / 9.6 | 0.0 / 0.9 | 0.0 / 37 | 55 / 5.3 |
| first gather: stand | every second | 89 / 71 | 61 / 67 | 7.3 / 7.2 | 14 / 15 | 3.6 / 2.4 | 9.5 / 2.4 | 5.3 / 6.4 |
| first gather: walk | every second | 0.0 / 9.1 | - / 15 | - / 0.0 | - / 20 | - / 2.3 | - / 55 | - / 8.4 |
| second gather: draw | every second | 0.0 / 21 | - / 57 | - / 2.0 | - / 16 | - / 0.0 | - / 24 | - / 1.5 |
| second gather: stand | every second | 79 / 70 | 77 / 64 | 0.0 / 10 | 11 / 11 | 3.8 / 0.6 | 2.2 / 3.7 | 6.6 / 11 |
| second gather: walk | every second | 12 / 58 | 20 / 27 | 36 / 45 | 4.0 / 7.9 | 0.0 / 1.9 | 0.0 / 5.9 | 40 / 13 |
| third gather: draw | every second | 34 / 37 | 11 / 36 | 7.2 / 22 | 35 / 15 | 0.0 / 1.2 | 8.7 / 17 | 38 / 8.9 |
| third gather: stand | every second | 60 / 57 | 50 / 63 | 20 / 13 | 13 / 11 | 1.2 / 1.9 | 5.4 / 4.1 | 9.9 / 7.2 |
| The Hoardmonger: boss | every second | 146 / 166 | 44 / 64 | 36 / 11 | 10.0 / 11 | 2.2 / 1.5 | 2.7 / 4.6 | 5.0 / 7.4 |
| walk to the valley: walk | every second | 1.2 / 8.0 | 0.0 / 7.0 | 0.0 / 0.3 | 0.0 / 33 | 0.0 / 1.0 | 0.0 / 17 | 100 / 41 |
| valley: draw | every second | 13 / 2.4 | 0.0 / 43 | 0.0 / 4.4 | 0.0 / 19 | 0.0 / 0.0 | 0.0 / 34 | 100 / 0.0 |
| valley: stand | every second | 90 / 103 | 52 / 53 | 24 / 17 | 8.3 / 15 | 2.2 / 2.2 | 4.7 / 6.0 | 8.9 / 7.8 |
| valley: walk | every second | 1.8 / 8.6 | 0.0 / 30 | 0.0 / 3.9 | 0.0 / 7.2 | 29 / 1.2 | 14 / 48 | 57 / 9.7 |
| snow field: draw | every second | 31 / 45 | 36 / 42 | 0.0 / 16 | 24 / 9.7 | 0.0 / 0.1 | 10 / 28 | 30 / 3.3 |
| snow field: stand | every second | 90 / 101 | 61 / 43 | 6.6 / 34 | 14 / 12 | 2.5 / 1.2 | 4.2 / 2.8 | 11 / 6.8 |
| snow field: walk | every second | 0.8 / 5.1 | 0.0 / 2.9 | 0.0 / 3.7 | 0.0 / 7.4 | 0.0 / 4.1 | 0.0 / 57 | 100 / 25 |
| ridge: draw | every second | 12 / 57 | 8.0 / 40 | 0.0 / 24 | 0.0 / 13 | 0.0 / 0.5 | 0.0 / 16 | 92 / 7.1 |
| ridge: stand | every second | 111 / 128 | 43 / 50 | 22 / 22 | 12 / 13 | 2.5 / 1.4 | 3.8 / 6.6 | 16 / 7.0 |
| Sentinel of Winter: boss | every second | 181 / 205 | 24 / 47 | 42 / 28 | 13 / 13 | 3.0 / 1.2 | 6.9 / 2.4 | 11 / 7.8 |
| walk to the stairs: walk | every second | 0.5 / 22 | 0.0 / 31 | 0.0 / 25 | 0.0 / 13 | 0.0 / 1.9 | 0.0 / 16 | 100 / 13 |
| stairs and causeway 2: draw | every second | 3.2 / 6.6 | 38 / 50 | 0.0 / 4.7 | 0.0 / 16 | 0.0 / 0.0 | 31 / 20 | 31 / 8.2 |
| stairs and causeway 2: stand | every second | 84 / 70 | 51 / 54 | 18 / 24 | 13 / 13 | 0.6 / 1.0 | 13 / 1.9 | 5.3 / 6.5 |
| stairs and causeway 2: walk | every second | 3.5 / 1.2 | 29 / 0.0 | 29 / 0.0 | 0.0 / 17 | 0.0 / 17 | 43 / 63 | 0.0 / 3.3 |
| Loa Speaker Nanea: stand | every second | 16 / 20 | 79 / 58 | 8.1 / 20 | 8.1 / 6.8 | 0.0 / 2.1 | 0.0 / 1.5 | 4.8 / 11 |
| Loa Speaker Nanea: walk | every second | 0.8 / 11 | 0.0 / 2.1 | 0.0 / 0.8 | 0.0 / 15 | 0.0 / 1.3 | 0.0 / 74 | 100 / 7.0 |
| Nalorakk: boss | every second | 94 / 78 | 44 / 63 | 26 / 9.6 | 14 / 8.6 | 1.6 / 2.2 | 5.9 / 5.0 | 8.8 / 12 |
| ridge: walk | every second | 25 / 27 | 2.0 / 22 | 0.0 / 10 | 18 / 17 | 0.0 / 0.0 | 19 / 42 | 61 / 8.3 |
| Loa Speaker Nanea: draw | every second | 81 / 25 | 46 / 51 | 22 / 28 | 14 / 6.5 | 3.4 / 0.3 | 9.6 / 1.5 | 5.3 / 12 |
| Nalorakk's pack: draw | every second | 120 / 11 | 34 / 22 | 20 / 2.6 | 15 / 17 | 1.5 / 0.7 | 9.4 / 57 | 20 / 1.1 |
| Nalorakk's pack: stand | every second | 0.0 / 107 | - / 57 | - / 15 | - / 10 | - / 4.5 | - / 4.0 | - / 8.7 |

### At the begin of each cast in combat

| kind | spell | a minute | lowest member, middle | somebody under 90, % | under 70, % | a member under 90 loses 20 and more in 4 s, % | target's health, middle | target at 90 and more, % |
|---|---|---|---|---|---|---|---|---|
| heal | all | 23 / 23 | 67 / 85 | 86 / 62 | 57 / 24 | 74 / 44 | 76 / 88 | 29 / 46 |
| heal | Riptide | 7.0 / 8.3 | 75 / 91 | 76 / 48 | 42 / 15 | 63 / 33 | 80 / 99 | 38 / 63 |
| heal | Healing Wave | 5.2 / 6.0 | 65 / 79 | 88 / 75 | 58 / 33 | 75 / 56 | 74 / 83 | 20 / 32 |
| heal | Chain Heal | 6.5 / 3.0 | 67 / 80 | 85 / 74 | 59 / 27 | 76 / 53 | 79 / 84 | 30 / 38 |
| heal | Healing Stream Totem | 2.3 / 2.8 | 59 / 91 | 100 / 48 | 74 / 17 | 93 / 30 | - / - | - / - |
| heal | Unleash Life | 1.3 / 1.4 | 52 / 78 | 100 / 81 | 79 / 36 | 79 / 61 | 55 / 83 | 6.1 / 26 |
| heal | Stormstream Totem | 1.0 / 1.2 | 57 / 75 | 100 / 73 | 85 / 41 | 85 / 43 | - / - | - / - |
| heal | Concentrated Silvermoon Health Potion | 0.0 / 0.0 | 10 / 57 | 100 / 92 | 100 / 75 | 100 / 83 | - / - | - / - |
| damage | all | 7.6 / 7.3 | 87 / 99 | 57 / 17 | 14 / 1.0 | 34 / 8.3 | - / 95 | - / 62 |
| damage | Chain Lightning | 0.9 / 2.8 | 85 / 98 | 82 / 17 | 9.1 / 0.4 | 77 / 12 | - / - | - / - |
| damage | Lava Burst | 3.4 / 1.9 | 88 / 100 | 55 / 11 | 17 / 0.7 | 29 / 4.0 | - / - | - / - |
| damage | Flame Shock | 1.8 / 1.6 | 89 / 99 | 50 / 16 | 15 / 0.3 | 28 / 5.7 | - / - | - / - |
| damage | Lightning Bolt | 1.5 / 0.6 | 86 / 100 | 59 / 4.0 | 10 / 0.0 | 31 / 1.5 | - / - | - / - |
| damage | Unstable Felheart Crystal | 0.0 / 0.5 | - / 90 | - / 51 | - / 9.8 | - / 20 | - / 95 | - / 62 |

### Other casts of the healer in combat, a minute

| spell | log / ours |
|---|---|
| Surging Totem | 1.9 / 1.7 |
| Totemic Projection | 2.0 / 1.1 |
| Nature's Swiftness | 0.7 / 0.8 |
| Ghost Wolf | 0.7 / 0.6 |
| Purify Spirit | 0.6 / 0.6 |
| Wind Shear | 0.4 / 0.6 |
| Spirit Walk | 0.3 / 0.5 |
| Astral Shift | 0.2 / 0.4 |
| Soulcoiler Ritual Vessel | 0.3 / 0.4 |
| Healing Tide Totem | 0.3 / 0.3 |
| Spiritwalker's Grace | 0.0 / 0.2 |
| Spirit Link Totem | 0.2 / 0.2 |
| spell 1291791 | 0.0 / 0.2 |
| Bloodlust | 0.1 / 0.1 |
| Capacitor Totem | 0.0 / 0.1 |
| Poison Cleansing Totem | 0.1 / 0.1 |
| Healing Surge | 0.0 / 0.0 |
| Defensive Stance | 0.2 / 0.0 |
| Skyfury | 0.0 / 0.0 |
| Placing Offering | 0.2 / 0.0 |

### The healer's heals

| spell | heals a minute | % of a member's health a minute | overhealing % |
|---|---|---|---|
| Chain Heal | 50 / 50 | 149 / 108 | 32 / 48 |
| Healing Wave | 7.5 / 7.4 | 113 / 85 | 20 / 35 |
| Riptide | 63 / 79 | 85 / 60 | 38 / 59 |
| Healing Rain | 160 / 147 | 89 / 56 | 51 / 65 |
| Healing Stream Totem | 73 / 68 | 83 / 53 | 17 / 42 |
| Stormstream Totem | 48 / 45 | 58 / 39 | 33 / 50 |
| Ancestral Awakening | 7.8 / 6.4 | 45 / 38 | 27 / 17 |
| Tidewaters | 8.9 / 15 | 27 / 26 | 44 / 64 |
| Earthliving Weapon | 110 / 123 | 32 / 23 | 47 / 63 |
| Healing Tide | 9.4 / 7.8 | 37 / 21 | 33 / 49 |
| Earth Shield | 15 / 12 | 34 / 21 | 0.7 / 0.3 |
| Unleash Life | 1.3 / 1.5 | 24 / 18 | 6.0 / 25 |
| Stormswell | 3.0 / 2.9 | 30 / 14 | 18 / 58 |
| Rune of Unleashed Fire | 7.6 / 7.9 | 5.2 / 16 | 42 / 30 |
| Spirit Link | 2.2 / 1.9 | 15 / 13 | 0.0 / 0.0 |
| Nature's Guardian | 0.3 / 0.3 | 12 / 10 | 0.0 / 0.1 |

### Deaths and near deaths

| side | what | a key | health before the first blow, middle | of them under 90 | not from full health | all |
|---|---|---|---|---|---|---|
| log | deaths | 1.00 | 100.0 | 0 | 1 | 1 |
| log | under 25 % | 24.0 | 100.0 | 2 | 3 | 24 |
| ours | deaths | 1.75 | 100.0 | 7 | 4 | 21 |
| ours | under 25 % | 12.8 | 100.0 | 6 | 8 | 153 |

### Deaths that full health some seconds before the end would have prevented

| side | 4 s | 2 s | 1 s | 0.3 s | not even then |
|---|---|---|---|---|---|
| log | 1 | 1 | 1 | 1 | 0 |
| ours | 7 | 14 | 15 | 15 | 6 |

### The deaths

| key | s | part | member | health before | lowest from full | blows | over s | lives when full s before | the last blows, % of its health | the healer's casts of the last 8 s |
|---|---|---|---|---|---|---|---|---|---|---|
| log | 124.9 | second gather: stand | Warrior-Arms | 100.0 | 4.40 | 11 | 5.78 | 4 | Razor Dive 20, Feast of Misery 22, Razor Dive 19, Feast of Misery 22, Razor Dive 19, Feast of Misery 22, Razor Dive 19, Feast of Misery 18 | -7.1 Riptide on another, -5.8 Healing Stream Totem, -5.8 Chain Heal on another, -4.7 Healing Tide Totem, -4.7 Chain Heal on another, -3.7 Healing Wave on another, -1.4 Riptide on it |
| zbf ab | 531.2 | The Hoardmonger: boss | Warrior-Arms | 82.1 | -2.13 | 8 | 10.0 | 2 | Toxic Spores 8, Toxic Spores 9, Toxic Spores 7, Toxic Spores 9, Toxic Spores 11, Hearty Bellow 82, Toxic Spores 11, Hearty Bellow 15 | -7.3 Healing Wave on another, -5.6 Riptide on another, -4.2 Unleash Life on another, -2.8 Healing Wave on another, -1.4 Riptide on another, -1.0 Spiritwalker's Grace on another |
| zbf ab | 1664.0 | Nalorakk: boss | Warrior-Arms | 100.0 | -11.5 | 1 | -0.00 | - | Echoing Maul 111 | -7.2 Surging Totem, -5.8 Lava Burst, -4.6 Lava Burst, -3.0 Healing Wave on another, -1.8 Riptide on it |
| zbf af | 1079.9 | ridge: stand | Druid-Feral | 52.3 | 3.41 | 18 | 11.5 | 4 | Rumbling Ward 12, Cryo Surge 23, Harsh Winter 20, Rumbling Ward 12, Cryo Surge 25, Harsh Winter 20, Cryo Surge 22, Rumbling Ward 14 | -7.4 Purify Spirit, -6.2 Riptide on it, -5.0 Healing Stream Totem, -4.0 Chain Heal on another, -2.7 Healing Wave on another |
| zbf af | 1102.2 | ridge: stand | Rogue-Outlaw | 100.0 | -10.9 | 14 | 10.0 | 4 | Rumbling Ward 13, Cryo Surge 19, Cryo Surge 22, Rumbling Ward 11, Cryo Surge 23, Glacial Tomb 21, Cryo Surge 21, Rumbling Ward 14 | -7.0 Purify Spirit, -6.4 Totemic Projection, -4.5 Riptide on it, -3.2 Healing Wave on it, -1.8 Healing Wave on it, -0.0 Healing Wave on another |
| zbf af | 1111.6 | ridge: stand | Monk-Brewmaster | 100.0 | -18.6 | 42 | 10.3 | 2 | Frostbite 12, Stagger 10, swing 15, Stagger 11, Stagger 11, Stagger 10, Stagger 10, Harsh Winter 5 | -7.6 Chain Heal on it, -7.4 broken cast, -5.9 Riptide on it, -4.5 Purify Spirit, -1.7 Healing Stream Totem, -0.9 broken cast, -0.7 Riptide on another |
| zbf af | 1112.4 | ridge: stand | Warrior-Arms | 94.7 | -22.8 | 11 | 11.1 | - | Rumbling Ward 12, Rumbling Ward 11, Cryo Surge 22, Rumbling Ward 9, Rumbling Ward 9, swing 30, swing 45, swing 47 | -6.7 Riptide on another, -5.3 Purify Spirit, -2.5 Healing Stream Totem, -1.7 broken cast, -1.5 Riptide on another, -0.7 Soulcoiler Ritual Vessel, -0.4 broken cast |
| zbf af | 1112.8 | ridge: stand | Shaman-Restoration | 85.2 | -12.4 | 12 | 11.6 | - | Rumbling Ward 5, Rumbling Ward 5, Rumbling Ward 5, Rumbling Ward 5, swing 26, swing 26, swing 26, swing 30 |  |
| zbg ab | 636.8 | valley: walk | Warrior-Arms | 100.0 | -28.0 | 7 | 5.99 | 4 | Razor Dive 19, Razor Dive 21, Razor Dive 19, Razor Dive 21, Razor Dive 21, Razor Dive 21, Razor Dive 23 | -7.8 Healing Stream Totem, -6.3 spell 1291791, -4.5 broken cast |
| zbg aj | 520.0 | The Hoardmonger: boss | Shaman-Restoration | 71.4 | -4.97 | 12 | 12.0 | 2 | Toxic Spores 8, Hearty Bellow 78, Toxic Spores 8, Bonespiked 10, Bonespiked 10, Hearty Bellow 14, Hearty Bellow 14, Toxic Spores 10 |  |
| zbg an | 417.6 | The Hoardmonger: boss | Warrior-Arms | 100.0 | -4.98 | 11 | 10.9 | 2 | Toxic Spores 10, Hearty Bellow 68, Toxic Spores 9, Bonespiked 9, Hearty Bellow 10, Hearty Bellow 12, Hearty Bellow 12, Bonespiked 12 | -6.9 Chain Heal on another, -5.1 Riptide on another, -3.0 Spiritwalker's Grace on another, -2.8 Chain Heal on it, -1.5 broken cast, 0.0 Riptide on another |
| zbg an | 646.3 | valley: stand | Monk-Brewmaster | 96.5 | -1.38 | 41 | 11.5 | 2 | swing 9, Stagger 13, Stagger 13, swing 8, Stagger 13, swing 7, swing 7, swing 13 | -6.9 Surging Totem, -5.2 Healing Wave on another, -3.8 Wind Shear, -3.6 Healing Wave on another, -2.2 Riptide on another, -1.5 broken cast, -0.8 Unleash Life on another |
| zbg an | 648.3 | valley: stand | Druid-Feral | 100.0 | -25.1 | 10 | 1.78 | - | swing 18, swing 12, swing 14, swing 14, swing 14, swing 14, swing 23, swing 27 | -7.2 Healing Wave on another, -5.8 Wind Shear, -5.6 Healing Wave on another, -4.2 Riptide on another, -3.5 broken cast, -2.8 Unleash Life on another, -1.4 Capacitor Totem, -0.3 Spirit Link Totem |
| zbg an | 652.0 | valley: stand | Warrior-Arms | 100.0 | -75.0 | 3 | 1.64 | - | swing 19, swing 44, swing 131 | -7.9 Riptide on another, -7.2 broken cast, -6.4 Unleash Life on another, -5.0 Capacitor Totem, -4.0 Spirit Link Totem, -2.8 Healing Stream Totem, -1.8 Riptide on it |
| zbg an | 655.5 | valley: stand | Shaman-Restoration | 100.0 | -21.9 | 15 | 11.9 | 2 | Razor Dive 15, Rotten Supplies 12, Rotten Supplies 12, Rotten Supplies 12, swing 32, swing 33, swing 32, swing 40 |  |
| zbg an | 656.0 | valley: stand | Rogue-Outlaw | 100.0 | -5.04 | 6 | 1.27 | 1 | Earth Bolt 27, swing 16, swing 23, swing 24, swing 24 | -6.8 Healing Stream Totem, -5.8 Riptide on another, -3.9 Soulcoiler Ritual Vessel |
| zbg an | 1126.5 | ridge: stand | Shaman-Restoration | 100.0 | -23.4 | 18 | 9.11 | 4 | Cryo Surge 12, Rumbling Ward 9, Harsh Winter 15, Cryo Surge 18, Cryo Surge 18, Rumbling Ward 9, Harsh Winter 15, Cryo Surge 24 |  |
| zbg an | 1137.5 | ridge: stand | Druid-Feral | 100.0 | 0.16 | 14 | 12.0 | 4 | Harsh Winter 14, Rumbling Ward 8, Harsh Winter 11, Rumbling Ward 7, Harsh Winter 15, Cryo Surge 19, Cryo Surge 19, Harsh Winter 25 |  |
| zbg an | 1138.4 | ridge: stand | Warrior-Arms | 66.8 | 40.1 | 13 | 12.0 | 4 | Rumbling Ward 10, Harsh Winter 19, Rumbling Ward 10, Harsh Winter 19, Cryo Surge 22, Harsh Winter 24, Rumbling Ward 13, Harsh Winter 24 |  |
| zbg an | 1143.2 | ridge: stand | Rogue-Outlaw | 65.0 | 29.8 | 22 | 11.2 | 4 | Cryo Surge 14, Rumbling Ward 6, Glacial Tomb 19, Harsh Winter 19, Cryo Surge 11, Rumbling Ward 7, Cryo Surge 14, Glacial Tomb 20 |  |
| zbg an | 1144.2 | ridge: stand | Monk-Brewmaster | 75.3 | -4.21 | 58 | 12.0 | 2 | Stagger 8, Rumbling Ward 4, swing 5, swing 5, swing 7, swing 10, Stagger 10, Harsh Winter 8 |  |
| zbh aj | 1874.0 | Nalorakk: boss | Warrior-Arms | 100.0 | -11.9 | 1 | 0.00 | - | Echoing Maul 112 | -7.3 Healing Wave on another, -5.9 Riptide on it, -2.4 Unleash Life on another, -1.1 Riptide on another |


## Shaman-Restoration, log 27700909: how full the healer keeps its party; every cell log / ours over 9 keys

- source: in combat: a blow by or on the party, gaps up to 5 s closed; % of maximum health
- source: a log's health stands between its events, ours is sampled twice a second and at every hit and heal

### Member seconds in combat

| part | role | member s a key | at 99 % and more | under 90 % | under 70 % | under 50 % |
|---|---|---|---|---|---|---|
| all | tank | 1395 / 1547 | 51 / 72 | 30 / 13 | 8.4 / 1.7 | 1.1 / 0.2 |
| all | healer | 1386 / 1547 | 63 / 70 | 26 / 18 | 11 / 4.8 | 2.1 / 0.8 |
| all | dps | 4169 / 4642 | 68 / 79 | 23 / 13 | 8.5 / 3.3 | 1.6 / 0.6 |
| first gather: draw | tank | 14 / 24 | 96 / 78 | 3.6 / 5.2 | 0.0 / 0.0 | 0.0 / 0.0 |
| first gather: draw | healer | 14 / 24 | 71 / 80 | 27 / 8.9 | 0.0 / 0.2 | 0.0 / 0.0 |
| first gather: draw | dps | 41 / 73 | 82 / 83 | 16 / 9.1 | 0.0 / 0.0 | 0.0 / 0.0 |
| first gather: stand | tank | 72 / 70 | 47 / 82 | 36 / 7.3 | 16 / 0.6 | 2.8 / 0.0 |
| first gather: stand | healer | 72 / 70 | 57 / 65 | 32 / 18 | 8.3 / 2.6 | 0.3 / 0.4 |
| first gather: stand | dps | 218 / 210 | 60 / 81 | 28 / 10 | 9.5 / 1.1 | 2.0 / 0.1 |
| first gather: walk | tank | 7.0 / 4.8 | 100 / 87 | 0.0 / 11 | 0.0 / 0.0 | 0.0 / 0.0 |
| first gather: walk | healer | 7.0 / 4.8 | 14 / 80 | 0.0 / 15 | 0.0 / 1.7 | 0.0 / 0.0 |
| first gather: walk | dps | 21 / 14 | 67 / 97 | 0.0 / 2.1 | 0.0 / 0.0 | 0.0 / 0.0 |
| second gather: draw | tank | 1.5 / 6.9 | 100 / 78 | 0.0 / 15 | 0.0 / 0.8 | 0.0 / 0.4 |
| second gather: draw | healer | 1.5 / 6.9 | 0.0 / 100 | 0.0 / 0.4 | 0.0 / 0.0 | 0.0 / 0.0 |
| second gather: draw | dps | 4.5 / 21 | 67 / 99 | 0.0 / 0.9 | 0.0 / 0.0 | 0.0 / 0.0 |
| second gather: stand | tank | 72 / 74 | 40 / 75 | 37 / 12 | 0.0 / 0.7 | 0.0 / 0.0 |
| second gather: stand | healer | 72 / 74 | 78 / 79 | 12 / 10 | 5.9 / 1.5 | 0.3 / 0.0 |
| second gather: stand | dps | 218 / 222 | 73 / 88 | 20 / 7.2 | 7.8 / 0.6 | 0.8 / 0.0 |
| second gather: walk | tank | 0.5 / 1.4 | 100 / 90 | 0.0 / 10 | 0.0 / 0.0 | 0.0 / 0.0 |
| second gather: walk | healer | 0.5 / 1.4 | 100 / 100 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| second gather: walk | dps | 1.5 / 4.2 | 100 / 100 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| third gather: draw | tank | 60 / 66 | 45 / 70 | 46 / 9.7 | 18 / 0.2 | 3.8 / 0.1 |
| third gather: draw | healer | 60 / 66 | 87 / 82 | 2.9 / 6.4 | 0.0 / 1.4 | 0.0 / 0.0 |
| third gather: draw | dps | 180 / 198 | 93 / 89 | 5.4 / 4.7 | 1.1 / 0.6 | 0.0 / 0.3 |
| third gather: stand | tank | 71 / 0.0 | 57 / - | 24 / - | 4.2 / - | 0.0 / - |
| third gather: stand | healer | 71 / 0.0 | 48 / - | 39 / - | 27 / - | 2.8 / - |
| third gather: stand | dps | 212 / 0.0 | 59 / - | 32 / - | 14 / - | 1.8 / - |
| The Hoardmonger: boss | tank | 127 / 182 | 45 / 61 | 33 / 18 | 4.3 / 1.9 | 0.0 / 0.2 |
| The Hoardmonger: boss | healer | 127 / 182 | 40 / 55 | 47 / 34 | 20 / 14 | 3.1 / 2.9 |
| The Hoardmonger: boss | dps | 382 / 545 | 50 / 65 | 39 / 23 | 19 / 7.8 | 2.1 / 1.6 |
| walk to the valley: walk | tank | 18 / 4.2 | 100 / 50 | 0.0 / 39 | 0.0 / 9.8 | 0.0 / 0.7 |
| walk to the valley: walk | healer | 18 / 4.2 | 100 / 63 | 0.0 / 14 | 0.0 / 2.0 | 0.0 / 0.0 |
| walk to the valley: walk | dps | 52 / 13 | 89 / 75 | 0.0 / 15 | 0.0 / 2.2 | 0.0 / 0.0 |
| valley: draw | tank | 52 / 14 | 49 / 79 | 35 / 10 | 16 / 0.0 | 0.0 / 0.0 |
| valley: draw | healer | 52 / 14 | 66 / 98 | 21 / 0.0 | 3.4 / 0.0 | 0.0 / 0.0 |
| valley: draw | dps | 156 / 41 | 76 / 96 | 12 / 2.4 | 3.5 / 0.0 | 0.3 / 0.0 |
| valley: stand | tank | 42 / 78 | 36 / 79 | 40 / 6.8 | 7.1 / 0.8 | 0.0 / 0.0 |
| valley: stand | healer | 42 / 78 | 51 / 81 | 42 / 9.1 | 17 / 0.9 | 1.8 / 0.0 |
| valley: stand | dps | 126 / 234 | 72 / 89 | 20 / 5.4 | 5.8 / 0.7 | 1.6 / 0.1 |
| valley: walk | tank | 0.8 / 2.8 | 100 / 93 | 0.0 / 5.9 | 0.0 / 0.0 | 0.0 / 0.0 |
| valley: walk | healer | 0.8 / 2.8 | 100 / 100 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| valley: walk | dps | 2.2 / 8.4 | 100 / 78 | 0.0 / 16 | 0.0 / 3.6 | 0.0 / 1.0 |
| snow field: draw | tank | 19 / 34 | 33 / 58 | 63 / 24 | 55 / 6.0 | 11 / 1.7 |
| snow field: draw | healer | 19 / 34 | 79 / 62 | 6.6 / 17 | 0.0 / 1.1 | 0.0 / 0.0 |
| snow field: draw | dps | 57 / 101 | 75 / 73 | 14 / 9.2 | 7.5 / 1.0 | 1.8 / 0.0 |
| snow field: stand | tank | 92 / 86 | 38 / 59 | 40 / 24 | 14 / 6.2 | 1.4 / 0.6 |
| snow field: stand | healer | 92 / 86 | 73 / 59 | 21 / 18 | 15 / 3.6 | 5.4 / 0.1 |
| snow field: stand | dps | 278 / 257 | 71 / 75 | 21 / 11 | 5.5 / 1.7 | 1.3 / 0.5 |
| snow field: walk | tank | 0.0 / 1.4 | - / 94 | - / 0.0 | - / 0.0 | - / 0.0 |
| snow field: walk | healer | 0.0 / 1.4 | - / 100 | - / 0.0 | - / 0.0 | - / 0.0 |
| snow field: walk | dps | 0.0 / 4.2 | - / 91 | - / 7.2 | - / 1.3 | - / 0.0 |
| ridge: draw | tank | 12 / 55 | 36 / 75 | 34 / 12 | 16 / 1.6 | 4.0 / 0.1 |
| ridge: draw | healer | 12 / 55 | 100 / 72 | 0.0 / 10 | 0.0 / 0.8 | 0.0 / 0.1 |
| ridge: draw | dps | 38 / 165 | 100 / 79 | 0.0 / 8.4 | 0.0 / 0.5 | 0.0 / 0.0 |
| ridge: stand | tank | 196 / 121 | 44 / 58 | 33 / 22 | 6.1 / 5.1 | 0.0 / 1.0 |
| ridge: stand | healer | 196 / 121 | 46 / 35 | 30 / 33 | 6.1 / 3.8 | 0.1 / 0.3 |
| ridge: stand | dps | 586 / 364 | 51 / 47 | 28 / 31 | 5.1 / 8.4 | 0.2 / 0.8 |
| Sentinel of Winter: boss | tank | 104 / 184 | 54 / 76 | 20 / 8.8 | 1.2 / 0.4 | 0.0 / 0.0 |
| Sentinel of Winter: boss | healer | 104 / 184 | 79 / 74 | 17 / 18 | 3.4 / 2.3 | 0.0 / 0.1 |
| Sentinel of Winter: boss | dps | 311 / 552 | 79 / 84 | 16 / 9.1 | 3.9 / 1.2 | 0.2 / 0.1 |
| walk to the stairs: walk | tank | 0.2 / 2.6 | 100 / 100 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| walk to the stairs: walk | healer | 0.2 / 2.6 | 100 / 100 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| walk to the stairs: walk | dps | 0.8 / 7.7 | 67 / 98 | 33 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| stairs and causeway 2: draw | tank | 4.2 / 5.6 | 0.0 / 35 | 76 / 45 | 29 / 4.0 | 0.0 / 0.0 |
| stairs and causeway 2: draw | healer | 4.2 / 5.6 | 100 / 99 | 0.0 / 0.5 | 0.0 / 0.0 | 0.0 / 0.0 |
| stairs and causeway 2: draw | dps | 13 / 17 | 86 / 100 | 9.8 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| stairs and causeway 2: stand | tank | 94 / 73 | 37 / 68 | 40 / 12 | 17 / 0.5 | 4.5 / 0.0 |
| stairs and causeway 2: stand | healer | 85 / 73 | 51 / 61 | 43 / 28 | 24 / 9.5 | 4.4 / 1.6 |
| stairs and causeway 2: stand | dps | 267 / 219 | 56 / 73 | 35 / 15 | 15 / 3.8 | 4.9 / 0.4 |
| stairs and causeway 2: walk | tank | 1.5 / 0.6 | 100 / 100 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| stairs and causeway 2: walk | healer | 1.5 / 0.6 | 100 / 100 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| stairs and causeway 2: walk | dps | 4.5 / 1.9 | 100 / 100 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| Loa Speaker Nanea: stand | tank | 74 / 25 | 68 / 95 | 23 / 1.0 | 9.9 / 0.1 | 0.0 / 0.0 |
| Loa Speaker Nanea: stand | healer | 74 / 25 | 62 / 63 | 31 / 30 | 11 / 13 | 2.7 / 3.9 |
| Loa Speaker Nanea: stand | dps | 220 / 75 | 63 / 70 | 32 / 22 | 17 / 8.8 | 6.3 / 2.2 |
| Loa Speaker Nanea: walk | tank | 0.8 / 12 | 67 / 77 | 0.0 / 19 | 0.0 / 0.0 | 0.0 / 0.0 |
| Loa Speaker Nanea: walk | healer | 0.8 / 12 | 100 / 100 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| Loa Speaker Nanea: walk | dps | 2.2 / 36 | 100 / 100 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| Nalorakk: boss | tank | 82 / 98 | 73 / 91 | 11 / 4.4 | 1.2 / 0.3 | 0.0 / 0.0 |
| Nalorakk: boss | healer | 82 / 98 | 71 / 73 | 22 / 23 | 10 / 9.5 | 5.5 / 2.6 |
| Nalorakk: boss | dps | 247 / 296 | 69 / 73 | 26 / 20 | 11 / 7.3 | 2.4 / 1.8 |
| ridge: walk | tank | 0.0 / 18 | - / 61 | - / 22 | - / 2.5 | - / 0.2 |
| ridge: walk | healer | 0.0 / 18 | - / 99 | - / 0.0 | - / 0.0 | - / 0.0 |
| ridge: walk | dps | 0.0 / 53 | - / 98 | - / 0.8 | - / 0.0 | - / 0.0 |
| Loa Speaker Nanea: draw | tank | 0.0 / 19 | - / 99 | - / 0.0 | - / 0.0 | - / 0.0 |
| Loa Speaker Nanea: draw | healer | 0.0 / 19 | - / 83 | - / 15 | - / 4.0 | - / 0.1 |
| Loa Speaker Nanea: draw | dps | 0.0 / 58 | - / 89 | - / 7.6 | - / 2.5 | - / 0.2 |
| Nalorakk's pack: draw | tank | 17 / 21 | 23 / 94 | 20 / 2.3 | 8.7 / 0.0 | 2.9 / 0.0 |
| Nalorakk's pack: draw | healer | 17 / 21 | 100 / 93 | 0.0 / 4.4 | 0.0 / 2.3 | 0.0 / 0.0 |
| Nalorakk's pack: draw | dps | 52 / 63 | 100 / 100 | 0.0 / 0.3 | 0.0 / 0.3 | 0.0 / 0.0 |
| Nalorakk's pack: stand | tank | 109 / 118 | 61 / 66 | 21 / 13 | 4.8 / 1.1 | 0.7 / 0.0 |
| Nalorakk's pack: stand | healer | 109 / 118 | 67 / 79 | 27 / 16 | 15 / 5.6 | 5.7 / 1.4 |
| Nalorakk's pack: stand | dps | 326 / 354 | 76 / 83 | 19 / 12 | 9.3 / 4.6 | 2.2 / 1.3 |
| snow field 2: draw | tank | 0.0 / 19 | - / 67 | - / 16 | - / 3.5 | - / 0.3 |
| snow field 2: draw | healer | 0.0 / 19 | - / 93 | - / 4.8 | - / 0.1 | - / 0.0 |
| snow field 2: draw | dps | 0.0 / 57 | - / 96 | - / 2.7 | - / 0.1 | - / 0.1 |
| snow field 2: stand | tank | 50 / 80 | 58 / 78 | 24 / 9.1 | 8.5 / 1.2 | 2.5 / 0.2 |
| snow field 2: stand | healer | 50 / 80 | 79 / 90 | 12 / 4.1 | 0.0 / 0.8 | 0.0 / 0.0 |
| snow field 2: stand | dps | 149 / 239 | 98 / 96 | 0.7 / 1.8 | 0.0 / 0.0 | 0.0 / 0.0 |
| snow field 2: walk | tank | 0.2 / 0.6 | 100 / 100 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| snow field 2: walk | healer | 0.2 / 0.6 | 100 / 100 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| snow field 2: walk | dps | 0.8 / 1.8 | 100 / 100 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |

### Health taken and given, % of a member's health a second of combat

| part | s a key | taken | by the healer | its overheal | by others | healer's share of what is taken |
|---|---|---|---|---|---|---|
| all | 1395 / 1547 | 23 / 16 | 13 / 10 | 8.8 / 15 | 9.6 / 6.2 | 58 / 63 |
| first gather: draw | 14 / 24 | 5.5 / 4.9 | 2.9 / 3.1 | 0.2 / 8.0 | 0.6 / 1.6 | 52 / 63 |
| first gather: stand | 72 / 70 | 38 / 21 | 19 / 13 | 11 / 22 | 19 / 8.6 | 49 / 62 |
| first gather: walk | 7.0 / 4.8 | 3.2 / 5.1 | 7.0 / 6.8 | 4.0 / 26 | 0.3 / 0.8 | 219 / 135 |
| second gather: draw | 1.5 / 6.9 | 0.0 / 6.1 | 0.2 / 1.8 | 0.0 / 17 | 0.0 / 3.7 | - / 30 |
| second gather: stand | 72 / 74 | 18 / 12 | 10 / 7.1 | 9.5 / 16 | 7.2 / 4.8 | 58 / 60 |
| second gather: walk | 0.5 / 1.4 | 0.0 / 0.0 | 1.6 / 6.5 | 22 / 37 | 4.5 / 4.2 | - / - |
| third gather: draw | 60 / 66 | 5.2 / 11 | 0.7 / 6.5 | 0.5 / 15 | 4.7 / 4.2 | 13 / 61 |
| third gather: stand | 71 / 0.0 | 28 / - | 16 / - | 8.3 / - | 12 / - | 58 / - |
| The Hoardmonger: boss | 127 / 182 | 32 / 24 | 22 / 15 | 7.1 / 13 | 11 / 8.8 | 70 / 64 |
| walk to the valley: walk | 18 / 4.2 | 0.3 / 0.1 | 0.0 / 7.2 | 2.7 / 10 | 0.0 / 2.6 | 0.0 / 5746 |
| valley: draw | 52 / 14 | 20 / 3.5 | 10 / 1.3 | 11 / 8.3 | 9.8 / 1.3 | 52 / 39 |
| valley: stand | 42 / 78 | 25 / 11 | 13 / 6.8 | 6.3 / 17 | 11 / 4.4 | 51 / 63 |
| valley: walk | 0.8 / 2.8 | 1.2 / 14 | 75 / 14 | 111 / 14 | 3.3 / 2.2 | 6116 / 104 |
| snow field: draw | 19 / 34 | 24 / 16 | 10 / 7.6 | 5.0 / 9.7 | 11 / 8.0 | 43 / 47 |
| snow field: stand | 92 / 86 | 27 / 22 | 13 / 13 | 10 / 17 | 14 / 9.9 | 49 / 58 |
| snow field: walk | 0.0 / 1.4 | - / 4.3 | - / 3.1 | - / 36 | - / 0.2 | - / 71 |
| ridge: draw | 12 / 55 | 6.6 / 13 | 2.1 / 7.8 | 3.1 / 16 | 4.7 / 5.3 | 32 / 58 |
| ridge: stand | 196 / 121 | 27 / 27 | 16 / 17 | 9.7 / 9.7 | 11 / 10 | 58 / 63 |
| Sentinel of Winter: boss | 104 / 184 | 13 / 12 | 7.5 / 8.5 | 8.1 / 14 | 6.2 / 3.8 | 58 / 70 |
| walk to the stairs: walk | 0.2 / 2.6 | 98 / 14 | 0.6 / 8.3 | 19 / 22 | 37 / 6.7 | 0.6 / 58 |
| stairs and causeway 2: draw | 4.2 / 5.6 | 7.0 / 18 | 0.6 / 5.4 | 0.0 / 15 | 0.8 / 11 | 8.5 / 30 |
| stairs and causeway 2: stand | 94 / 73 | 36 / 24 | 20 / 15 | 11 / 18 | 17 / 9.9 | 54 / 63 |
| stairs and causeway 2: walk | 1.5 / 0.6 | 0.0 / 0.0 | 0.0 / 0.2 | 16 / 100 | 0.0 / 0.1 | - / - |
| Loa Speaker Nanea: stand | 74 / 25 | 24 / 17 | 17 / 13 | 8.5 / 14 | 5.9 / 4.7 | 73 / 75 |
| Loa Speaker Nanea: walk | 0.8 / 12 | 0.0 / 0.0 | 64 / 0.3 | 101 / 5.7 | 2.2 / 0.1 | - / - |
| Nalorakk: boss | 82 / 98 | 20 / 18 | 13 / 13 | 13 / 18 | 6.2 / 5.6 | 68 / 71 |
| ridge: walk | 0.0 / 18 | - / 3.1 | - / 1.7 | - / 5.7 | - / 2.3 | - / 55 |
| Loa Speaker Nanea: draw | 0.0 / 19 | - / 9.6 | - / 7.0 | - / 22 | - / 2.0 | - / 73 |
| Nalorakk's pack: draw | 17 / 21 | 2.9 / 1.7 | 0.0 / 1.0 | 0.8 / 7.5 | 2.5 / 0.2 | 1.2 / 60 |
| Nalorakk's pack: stand | 109 / 118 | 19 / 16 | 12 / 9.5 | 9.6 / 16 | 8.0 / 7.1 | 60 / 59 |
| snow field 2: draw | 0.0 / 19 | - / 6.7 | - / 3.0 | - / 13 | - / 3.8 | - / 45 |
| snow field 2: stand | 50 / 80 | 5.9 / 5.4 | 3.8 / 2.9 | 11 / 16 | 2.9 / 2.7 | 64 / 54 |
| snow field 2: walk | 0.2 / 0.6 | 0.0 / 0.0 | 0.0 / 0.5 | 182 / 103 | 0.0 / 0.2 | - / - |

### From a hit under 80 % until 95 % again

| part | role | times a key | s, middle | s, 90 % | by the healer % | by itself % | by others % |
|---|---|---|---|---|---|---|---|
| all | tank | 84 / 61 | 3.5 / 1.6 | 9.6 / 5.1 | 33 / 39 | 67 / 60 | 0.0 / 0.8 |
| all | healer | 67 / 80 | 4.1 / 2.2 | 10 / 6.2 | 0.0 / 0.0 | 92 / 94 | 7.6 / 6.0 |
| all | dps | 237 / 196 | 2.6 / 1.7 | 8.3 / 5.3 | 57 / 59 | 37 / 36 | 6.6 / 4.6 |
| first gather: draw | tank | 1.0 / 0.2 | 0.5 / 5.4 | 0.5 / 7.8 | 0.0 / 40 | 0.0 / 60 | 0.0 / 0.0 |
| first gather: draw | healer | 1.0 / 0.2 | 6.6 / 6.2 | 6.6 / 12 | 0.0 / 0.0 | 100 / 100 | 0.0 / 0.0 |
| first gather: draw | dps | 2.0 / 1.8 | 5.0 / 3.9 | 7.8 / 5.8 | 76 / 73 | 24 / 20 | 0.0 / 7.3 |
| first gather: stand | tank | 3.0 / 2.6 | 5.7 / 1.1 | 10 / 3.1 | 25 / 33 | 75 / 66 | 0.0 / 1.3 |
| first gather: stand | healer | 4.0 / 4.2 | 3.0 / 1.5 | 7.8 / 5.0 | 0.0 / 0.0 | 91 / 96 | 9.3 / 4.0 |
| first gather: stand | dps | 22 / 9.8 | 1.3 / 0.7 | 8.3 / 3.1 | 47 / 51 | 46 / 44 | 7.1 / 5.3 |
| first gather: walk | tank | 0.0 / 0.3 | - / 2.2 | - / 3.8 | 0.0 / 79 | 0.0 / 21 | 0.0 / 0.0 |
| first gather: walk | healer | 0.0 / 0.4 | - / 1.1 | - / 22 | 0.0 / 0.0 | 0.0 / 100 | 0.0 / 0.1 |
| first gather: walk | dps | 0.0 / 0.1 | - / 0.6 | - / 0.6 | 0.0 / 100 | 0.0 / 0.0 | 0.0 / 0.0 |
| second gather: draw | tank | 0.0 / 0.8 | - / 1.1 | - / 5.1 | 0.0 / 23 | 0.0 / 77 | 0.0 / 0.0 |
| second gather: stand | tank | 5.0 / 2.6 | 4.9 / 1.9 | 5.8 / 4.2 | 56 / 45 | 44 / 54 | 0.0 / 1.3 |
| second gather: stand | healer | 2.0 / 2.4 | 4.0 / 1.6 | 5.0 / 4.4 | 0.0 / 0.0 | 100 / 97 | 0.0 / 3.3 |
| second gather: stand | dps | 13 / 7.2 | 3.9 / 1.2 | 6.3 / 3.6 | 58 / 57 | 41 / 41 | 1.3 / 2.4 |
| second gather: walk | tank | 0.0 / 0.1 | - / 4.5 | - / 4.5 | 0.0 / 78 | 0.0 / 22 | 0.0 / 0.0 |
| third gather: draw | tank | 3.0 / 2.1 | 6.1 / 1.3 | 9.0 / 3.3 | 9.2 / 40 | 91 / 59 | 0.0 / 0.8 |
| third gather: draw | healer | 0.0 / 1.7 | - / 1.4 | - / 1.8 | 0.0 / 0.0 | 0.0 / 99 | 0.0 / 0.8 |
| third gather: draw | dps | 3.0 / 3.6 | 2.6 / 1.4 | 5.4 / 3.8 | 6.2 / 57 | 30 / 41 | 64 / 1.5 |
| third gather: stand | tank | 3.0 / 0.0 | 3.8 / - | 6.3 / - | 30 / 0.0 | 70 / 0.0 | 0.0 / 0.0 |
| third gather: stand | healer | 3.0 / 0.0 | 8.2 / - | 14 / - | 0.0 / 0.0 | 91 / 0.0 | 9.3 / 0.0 |
| third gather: stand | dps | 14 / 0.0 | 3.8 / - | 14 / - | 56 / 0.0 | 32 / 0.0 | 12 / 0.0 |
| The Hoardmonger: boss | tank | 9.0 / 9.9 | 4.2 / 1.7 | 6.5 / 5.0 | 28 / 40 | 72 / 58 | 0.0 / 1.4 |
| The Hoardmonger: boss | healer | 9.0 / 15 | 4.8 / 2.6 | 12 / 9.5 | 0.0 / 0.0 | 95 / 93 | 4.8 / 7.1 |
| The Hoardmonger: boss | dps | 23 / 35 | 4.7 / 2.1 | 14 / 8.7 | 65 / 57 | 30 / 38 | 4.9 / 4.9 |
| walk to the valley: walk | tank | 0.0 / 0.6 | - / 2.7 | - / 5.2 | 0.0 / 52 | 0.0 / 47 | 0.0 / 0.9 |
| valley: draw | tank | 3.0 / 0.2 | 4.7 / 6.4 | 8.3 / 7.8 | 29 / 46 | 71 / 54 | 0.0 / 0.0 |
| valley: draw | healer | 2.0 / 0.0 | 2.1 / - | 3.6 / - | 0.0 / 0.0 | 99 / 0.0 | 0.6 / 0.0 |
| valley: draw | dps | 7.0 / 0.4 | 2.1 / 2.1 | 2.6 / 3.6 | 53 / 67 | 41 / 26 | 5.8 / 7.3 |
| valley: stand | tank | 2.0 / 1.7 | 8.1 / 1.4 | 12 / 2.7 | 34 / 42 | 66 / 58 | 0.0 / 0.1 |
| valley: stand | healer | 3.0 / 2.0 | 4.2 / 1.2 | 10 / 3.9 | 0.0 / 0.0 | 89 / 97 | 11 / 3.0 |
| valley: stand | dps | 10 / 4.8 | 1.8 / 1.0 | 9.1 / 3.4 | 57 / 63 | 36 / 34 | 6.8 / 3.3 |
| valley: walk | tank | 0.0 / 0.2 | - / 8.0 | - / 8.0 | 0.0 / 82 | 0.0 / 18 | 0.0 / 0.0 |
| valley: walk | dps | 0.0 / 0.1 | - / 0.7 | - / 0.7 | 0.0 / 100 | 0.0 / 0.0 | 0.0 / 0.0 |
| snow field: draw | tank | 1.0 / 2.2 | 12 / 3.0 | 12 / 7.0 | 24 / 31 | 76 / 68 | 0.0 / 0.4 |
| snow field: draw | healer | 0.0 / 1.0 | - / 1.5 | - / 9.8 | 0.0 / 0.0 | 0.0 / 88 | 0.0 / 12 |
| snow field: draw | dps | 1.0 / 1.7 | 14 / 1.6 | 14 / 6.7 | 78 / 62 | 16 / 34 | 5.4 / 3.1 |
| snow field: stand | tank | 10 / 7.3 | 2.0 / 1.3 | 12 / 5.4 | 29 / 37 | 71 / 62 | 0.0 / 0.6 |
| snow field: stand | healer | 3.0 / 4.1 | 1.5 / 1.4 | 17 / 5.9 | 0.0 / 0.0 | 96 / 94 | 4.4 / 5.9 |
| snow field: stand | dps | 16 / 9.2 | 1.6 / 1.1 | 5.8 / 4.1 | 49 / 53 | 45 / 41 | 6.4 / 5.4 |
| snow field: walk | dps | 0.0 / 0.1 | - / 3.9 | - / 3.9 | 0.0 / 98 | 0.0 / 1.6 | 0.0 / 0.0 |
| ridge: draw | tank | 2.0 / 2.2 | 2.0 / 1.6 | 2.4 / 3.3 | 32 / 37 | 68 / 63 | 0.0 / 0.1 |
| ridge: draw | healer | 0.0 / 1.9 | - / 1.4 | - / 5.1 | 0.0 / 0.0 | 0.0 / 92 | 0.0 / 8.3 |
| ridge: draw | dps | 0.0 / 4.6 | - / 1.3 | - / 4.3 | 0.0 / 60 | 0.0 / 35 | 0.0 / 5.1 |
| ridge: stand | tank | 15 / 5.2 | 3.4 / 2.9 | 8.4 / 10.0 | 45 / 37 | 55 / 62 | 0.0 / 1.4 |
| ridge: stand | healer | 8.0 / 8.2 | 5.1 / 1.8 | 9.6 / 7.6 | 0.0 / 0.0 | 91 / 93 | 9.0 / 6.7 |
| ridge: stand | dps | 43 / 24 | 1.7 / 1.6 | 6.7 / 8.0 | 56 / 63 | 38 / 32 | 5.9 / 5.3 |
| Sentinel of Winter: boss | tank | 5.0 / 4.8 | 3.6 / 1.2 | 5.3 / 2.5 | 21 / 54 | 79 / 44 | 0.0 / 1.2 |
| Sentinel of Winter: boss | healer | 3.0 / 13 | 4.0 / 1.6 | 9.8 / 5.0 | 0.0 / 0.0 | 91 / 96 | 8.5 / 4.0 |
| Sentinel of Winter: boss | dps | 11 / 19 | 1.9 / 1.7 | 5.6 / 5.5 | 60 / 64 | 35 / 32 | 4.3 / 3.2 |
| stairs and causeway 2: draw | tank | 1.0 / 1.9 | 9.6 / 1.1 | 9.6 / 3.5 | 67 / 30 | 33 / 70 | 0.0 / 0.0 |
| stairs and causeway 2: stand | tank | 4.0 / 2.0 | 6.8 / 1.6 | 13 / 4.5 | 38 / 50 | 62 / 49 | 0.0 / 0.6 |
| stairs and causeway 2: stand | healer | 7.0 / 6.7 | 4.5 / 2.7 | 15 / 5.2 | 0.0 / 0.0 | 92 / 93 | 8.3 / 6.6 |
| stairs and causeway 2: stand | dps | 23 / 15 | 3.8 / 1.6 | 10 / 3.9 | 47 / 52 | 48 / 43 | 5.0 / 4.3 |
| Loa Speaker Nanea: stand | tank | 4.0 / 0.1 | 3.0 / 1.5 | 10 / 1.5 | 46 / 11 | 54 / 88 | 0.0 / 0.8 |
| Loa Speaker Nanea: stand | healer | 9.0 / 1.8 | 2.5 / 3.3 | 7.0 / 7.9 | 0.0 / 0.0 | 94 / 93 | 6.4 / 7.3 |
| Loa Speaker Nanea: stand | dps | 13 / 4.9 | 5.1 / 2.9 | 12 / 6.3 | 69 / 69 | 25 / 23 | 5.3 / 7.6 |
| Loa Speaker Nanea: walk | tank | 0.0 / 0.4 | - / 6.8 | - / 8.0 | 0.0 / 78 | 0.0 / 21 | 0.0 / 1.3 |
| Nalorakk: boss | tank | 3.0 / 1.9 | 2.5 / 1.2 | 4.2 / 3.7 | 47 / 57 | 53 / 42 | 0.0 / 1.5 |
| Nalorakk: boss | healer | 6.0 / 6.0 | 3.3 / 3.7 | 5.6 / 6.8 | 0.0 / 0.0 | 94 / 94 | 6.5 / 5.6 |
| Nalorakk: boss | dps | 17 / 24 | 4.0 / 2.6 | 5.7 / 5.1 | 59 / 64 | 31 / 30 | 9.3 / 5.1 |
| ridge: walk | tank | 0.0 / 0.9 | - / 4.0 | - / 8.3 | 0.0 / 34 | 0.0 / 66 | 0.0 / 0.0 |
| Loa Speaker Nanea: draw | healer | 0.0 / 1.2 | - / 2.3 | - / 3.7 | 0.0 / 0.0 | 0.0 / 97 | 0.0 / 3.2 |
| Loa Speaker Nanea: draw | dps | 0.0 / 2.6 | - / 2.0 | - / 3.3 | 0.0 / 74 | 0.0 / 21 | 0.0 / 4.6 |
| Nalorakk's pack: draw | tank | 1.0 / 0.1 | 3.6 / 0.6 | 3.6 / 0.6 | 0.0 / 80 | 100 / 20 | 0.0 / 0.0 |
| Nalorakk's pack: draw | healer | 0.0 / 0.3 | - / 3.5 | - / 6.1 | 0.0 / 0.0 | 0.0 / 100 | 0.0 / 0.0 |
| Nalorakk's pack: draw | dps | 0.0 / 0.2 | - / 4.2 | - / 5.3 | 0.0 / 68 | 0.0 / 32 | 0.0 / 0.0 |
| Nalorakk's pack: stand | tank | 7.0 / 5.4 | 1.9 / 1.8 | 3.2 / 3.9 | 39 / 42 | 61 / 58 | 0.0 / 0.3 |
| Nalorakk's pack: stand | healer | 6.0 / 6.8 | 4.8 / 3.1 | 10.0 / 5.4 | 0.0 / 0.0 | 85 / 93 | 15 / 7.5 |
| Nalorakk's pack: stand | dps | 19 / 19 | 3.0 / 2.2 | 5.1 / 4.5 | 56 / 54 | 36 / 41 | 7.9 / 5.1 |
| snow field 2: draw | tank | 0.0 / 1.7 | - / 1.3 | - / 4.4 | 0.0 / 33 | 0.0 / 66 | 0.0 / 1.2 |
| snow field 2: draw | healer | 0.0 / 0.1 | - / 7.8 | - / 7.8 | 0.0 / 0.0 | 0.0 / 100 | 0.0 / 0.0 |
| snow field 2: draw | dps | 0.0 / 0.4 | - / 1.5 | - / 3.1 | 0.0 / 61 | 0.0 / 39 | 0.0 / 0.8 |
| snow field 2: stand | tank | 2.0 / 2.2 | 4.3 / 1.8 | 5.0 / 5.0 | 43 / 36 | 57 / 63 | 0.0 / 0.9 |
| snow field 2: stand | healer | 1.0 / 0.8 | 0.0 / 2.0 | 0.0 / 4.8 | 0.0 / 0.0 | 100 / 98 | 0.0 / 2.0 |
| snow field 2: stand | dps | 0.0 / 1.6 | - / 1.1 | - / 2.1 | 0.0 / 62 | 0.0 / 38 | 0.0 / 0.2 |

### What the healer does, % of the seconds in combat

| part | the party | s a key | heal | damage | other cast | broken cast | nothing, moving | nothing, standing |
|---|---|---|---|---|---|---|---|---|
| all | every second | 1386 / 1547 | 34 / 48 | 31 / 23 | 12 / 11 | 3.6 / 1.3 | 8.3 / 8.8 | 10 / 7.9 |
| all | all at 90 and more | 583 / 1008 | 18 / 38 | 46 / 31 | 10 / 9.7 | 3.0 / 1.2 | 10 / 9.9 | 13 / 9.5 |
| all | lowest 70 to 90 | 434 / 386 | 38 / 63 | 28 / 11 | 14 / 12 | 3.5 / 1.1 | 6.9 / 7.1 | 9.2 / 5.2 |
| all | lowest 50 to 70 | 290 / 119 | 55 / 71 | 14 / 2.2 | 12 / 14 | 4.3 / 2.5 | 6.9 / 5.3 | 7.1 / 4.8 |
| all | lowest under 50 | 80 / 34 | 59 / 70 | 5.7 / 0.6 | 16 / 16 | 5.0 / 2.9 | 7.5 / 6.7 | 6.9 / 3.5 |
| first gather: draw | every second | 14 / 24 | 20 / 27 | 0.0 / 4.1 | 0.0 / 7.8 | 0.0 / 0.0 | 15 / 55 | 65 / 5.6 |
| first gather: stand | every second | 72 / 70 | 49 / 62 | 26 / 15 | 10 / 11 | 5.2 / 2.1 | 9.0 / 3.5 | 0.3 / 7.2 |
| first gather: walk | every second | 7.0 / 4.8 | 0.0 / 33 | 0.0 / 0.0 | 0.0 / 24 | 0.0 / 0.0 | 82 / 24 | 18 / 18 |
| second gather: draw | every second | 1.5 / 6.9 | 0.0 / 27 | 0.0 / 6.1 | 0.0 / 26 | 0.0 / 0.0 | 83 / 36 | 17 / 4.5 |
| second gather: stand | every second | 72 / 74 | 32 / 45 | 45 / 33 | 8.6 / 9.4 | 6.6 / 1.8 | 2.1 / 3.1 | 5.5 / 7.8 |
| second gather: walk | every second | 0.5 / 1.4 | 0.0 / 8.0 | 0.0 / 0.0 | 0.0 / 8.0 | 0.0 / 0.0 | 0.0 / 26 | 100 / 58 |
| third gather: draw | every second | 60 / 66 | 2.1 / 39 | 19 / 30 | 3.3 / 13 | 1.7 / 0.5 | 9.6 / 12 | 64 / 5.4 |
| third gather: stand | every second | 71 / 0.0 | 36 / - | 34 / - | 14 / - | 1.8 / - | 10 / - | 3.9 / - |
| The Hoardmonger: boss | every second | 127 / 182 | 50 / 60 | 26 / 17 | 11 / 10 | 4.3 / 1.2 | 6.3 / 5.9 | 2.4 / 5.9 |
| walk to the valley: walk | every second | 18 / 4.2 | 0.0 / 19 | 0.0 / 0.0 | 0.0 / 29 | 5.7 / 0.0 | 70 / 26 | 24 / 26 |
| valley: draw | every second | 52 / 14 | 31 / 22 | 38 / 26 | 11 / 22 | 4.3 / 2.0 | 1.4 / 27 | 15 / 1.6 |
| valley: stand | every second | 42 / 78 | 42 / 45 | 32 / 31 | 5.4 / 10 | 7.7 / 1.6 | 3.6 / 4.6 | 9.5 / 8.1 |
| valley: walk | every second | 0.8 / 2.8 | 0.0 / 50 | 0.0 / 0.0 | 0.0 / 19 | 0.0 / 0.0 | 100 / 28 | 0.0 / 3.0 |
| snow field: draw | every second | 19 / 34 | 54 / 37 | 6.6 / 7.4 | 7.9 / 17 | 0.0 / 0.0 | 32 / 35 | 0.0 / 3.6 |
| snow field: stand | every second | 92 / 86 | 26 / 50 | 33 / 24 | 28 / 11 | 2.4 / 0.4 | 5.9 / 3.5 | 5.1 / 12 |
| snow field: walk | every second | 0.0 / 1.4 | - / 24 | - / 0.0 | - / 41 | - / 0.0 | - / 16 | - / 20 |
| ridge: draw | every second | 12 / 55 | 30 / 39 | 0.0 / 29 | 8.0 / 13 | 0.0 / 0.4 | 18 / 9.7 | 44 / 9.1 |
| ridge: stand | every second | 196 / 121 | 35 / 52 | 27 / 18 | 16 / 12 | 3.8 / 1.0 | 5.0 / 8.9 | 14 / 9.0 |
| Sentinel of Winter: boss | every second | 104 / 184 | 27 / 44 | 42 / 34 | 14 / 12 | 3.6 / 1.5 | 6.3 / 3.0 | 6.5 / 5.8 |
| walk to the stairs: walk | every second | 0.2 / 2.6 | 0.0 / 12 | 0.0 / 0.0 | 0.0 / 32 | 0.0 / 0.0 | 0.0 / 18 | 100 / 38 |
| stairs and causeway 2: draw | every second | 4.2 / 5.6 | 0.0 / 44 | 29 / 11 | 0.0 / 16 | 0.0 / 0.0 | 18 / 22 | 53 / 6.0 |
| stairs and causeway 2: stand | every second | 85 / 73 | 45 / 56 | 33 / 21 | 12 / 12 | 4.7 / 2.3 | 4.1 / 3.0 | 1.2 / 6.5 |
| stairs and causeway 2: walk | every second | 1.5 / 0.6 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 | 67 / 91 | 33 / 8.7 |
| Loa Speaker Nanea: stand | every second | 74 / 25 | 48 / 54 | 29 / 26 | 11 / 4.8 | 1.4 / 1.1 | 6.5 / 1.7 | 4.8 / 12 |
| Loa Speaker Nanea: walk | every second | 0.8 / 12 | 0.0 / 7.3 | 0.0 / 3.0 | 0.0 / 12 | 0.0 / 9.1 | 0.0 / 61 | 100 / 7.5 |
| Nalorakk: boss | every second | 82 / 98 | 35 / 62 | 44 / 12 | 15 / 6.9 | 0.0 / 2.2 | 3.6 / 5.6 | 2.4 / 11 |
| ridge: walk | every second | 0.0 / 18 | - / 15 | - / 5.9 | - / 14 | - / 0.0 | - / 37 | - / 29 |
| Loa Speaker Nanea: draw | every second | 0.0 / 19 | - / 43 | - / 32 | - / 11 | - / 0.3 | - / 4.0 | - / 11 |
| Nalorakk's pack: draw | every second | 17 / 21 | 0.0 / 17 | 0.0 / 0.0 | 5.8 / 10 | 0.0 / 0.0 | 62 / 61 | 32 / 11 |
| Nalorakk's pack: stand | every second | 109 / 118 | 39 / 58 | 35 / 20 | 14 / 7.5 | 2.3 / 2.3 | 6.0 / 3.5 | 3.9 / 8.4 |
| snow field 2: draw | every second | 0.0 / 19 | - / 33 | - / 28 | - / 12 | - / 0.1 | - / 20 | - / 6.3 |
| snow field 2: stand | every second | 50 / 80 | 21 / 30 | 60 / 55 | 4.5 / 9.7 | 11 / 0.7 | 2.0 / 2.5 | 2.0 / 2.4 |
| snow field 2: walk | every second | 0.2 / 0.6 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 38 | 100 / 62 |

### At the begin of each cast in combat

| kind | spell | a minute | lowest member, middle | somebody under 90, % | under 70, % | a member under 90 loses 20 and more in 4 s, % | target's health, middle | target at 90 and more, % |
|---|---|---|---|---|---|---|---|---|
| heal | all | 20 / 22 | 69 / 88 | 84 / 55 | 50 / 18 | 59 / 34 | 76 / 91 | 26 / 51 |
| heal | Riptide | 6.1 / 8.1 | 72 / 95 | 82 / 41 | 47 / 10 | 52 / 23 | 75 / 100 | 26 / 69 |
| heal | Healing Wave | 1.2 / 6.0 | 64 / 83 | 93 / 71 | 70 / 25 | 53 / 44 | 65 / 85 | 10 / 35 |
| heal | Chain Heal | 7.4 / 2.8 | 68 / 82 | 87 / 66 | 53 / 25 | 65 / 45 | 79 / 86 | 29 / 43 |
| heal | Healing Stream Totem | 2.7 / 2.7 | 75 / 95 | 75 / 37 | 42 / 9.4 | 51 / 21 | - / - | - / - |
| heal | Unleash Life | 1.8 / 1.3 | 70 / 79 | 83 / 74 | 43 / 28 | 65 / 56 | 76 / 83 | 28 / 32 |
| heal | Stormstream Totem | 1.0 / 1.3 | 68 / 79 | 96 / 65 | 60 / 35 | 68 / 34 | - / - | - / - |
| damage | all | 12 / 8.9 | 94 / 100 | 37 / 10 | 8.6 / 0.3 | 24 / 3.8 | - / - | - / - |
| damage | Chain Lightning | 6.9 / 4.5 | 94 / 100 | 40 / 10 | 10 / 0.1 | 31 / 4.9 | - / - | - / - |
| damage | Lava Burst | 2.1 / 2.0 | 96 / 100 | 33 / 10 | 5.5 / 0.8 | 9.1 / 2.9 | - / - | - / - |
| damage | Flame Shock | 1.8 / 1.7 | 93 / 100 | 35 / 13 | 8.3 / 0.2 | 21 / 3.2 | - / - | - / - |
| damage | Lightning Bolt | 0.8 / 0.8 | 100 / 100 | 24 / 5.0 | 4.8 / 0.0 | 4.8 / 1.5 | - / - | - / - |

### Other casts of the healer in combat, a minute

| spell | log / ours |
|---|---|
| Surging Totem | 1.7 / 1.8 |
| Totemic Projection | 1.0 / 1.0 |
| Nature's Swiftness | 0.6 / 0.8 |
| Ghost Wolf | 1.2 / 0.7 |
| Purify Spirit | 0.7 / 0.5 |
| Wind Shear | 0.6 / 0.4 |
| Astral Shift | 0.2 / 0.4 |
| Soulcoiler Ritual Vessel | 0.4 / 0.4 |
| Healing Tide Totem | 0.3 / 0.3 |
| Spiritwalker's Grace | 0.3 / 0.2 |
| Spirit Link Totem | 0.1 / 0.2 |
| Light's Potential | 0.2 / 0.2 |
| spell 1291791 | 0.0 / 0.1 |
| Bloodlust | 0.1 / 0.1 |
| Poison Cleansing Totem | 0.1 / 0.1 |
| Capacitor Totem | 0.0 / 0.0 |
| Sheltered | 0.3 / 0.0 |
| Snowdrift | 0.2 / 0.0 |
| Defensive Stance | 0.2 / 0.0 |
| Earth Elemental | 0.0 / 0.0 |

### The healer's heals

| spell | heals a minute | % of a member's health a minute | overhealing % |
|---|---|---|---|
| Chain Heal | 56 / 49 | 149 / 90 | 35 / 54 |
| Healing Wave | 2.0 / 7.5 | 26 / 75 | 21 / 44 |
| Riptide | 60 / 85 | 69 / 47 | 40 / 67 |
| Healing Rain | 132 / 165 | 59 / 44 | 58 / 74 |
| Healing Stream Totem | 90 / 69 | 82 / 41 | 28 / 54 |
| Stormstream Totem | 50 / 48 | 53 / 33 | 38 / 60 |
| Ancestral Awakening | 4.2 / 5.1 | 20 / 32 | 20 / 16 |
| Earthliving Weapon | 115 / 135 | 30 / 22 | 58 / 72 |
| Tidewaters | 8.4 / 15 | 19 / 21 | 54 / 72 |
| Rune of Critical Mass | 6.3 / 8.6 | 29 / 19 | 68 / 85 |
| Healing Tide | 12 / 9.4 | 36 / 16 | 41 / 65 |
| Unleash Life | 1.8 / 1.3 | 22 / 16 | 29 / 28 |
| Earth Shield | 16 / 11 | 21 / 15 | 17 / 1.7 |
| Stormswell | 2.9 / 2.9 | 22 / 13 | 26 / 59 |
| Leech | 17 / 14 | 17 / 12 | 2.3 / 8.7 |
| Rune of Unleashed Fire | 7.0 / 7.9 | 14 / 12 | 43 / 42 |

### Deaths and near deaths

| side | what | a key | health before the first blow, middle | of them under 90 | not from full health | all |
|---|---|---|---|---|---|---|
| log | deaths | 2.00 | 100.0 | 0 | 0 | 2 |
| log | under 25 % | 20.0 | 100.0 | 1 | 3 | 20 |
| ours | deaths | 0.11 | 100.0 | 0 | 0 | 1 |
| ours | under 25 % | 5.89 | 100.0 | 2 | 1 | 53 |

### Deaths that full health some seconds before the end would have prevented

| side | 4 s | 2 s | 1 s | 0.3 s | not even then |
|---|---|---|---|---|---|
| log | 1 | 2 | 2 | 2 | 0 |
| ours | 0 | 0 | 0 | 0 | 1 |

### The deaths

| key | s | part | member | health before | lowest from full | blows | over s | lives when full s before | the last blows, % of its health | the healer's casts of the last 8 s |
|---|---|---|---|---|---|---|---|---|---|---|
| log | 1196.7 | stairs and causeway 2: stand | Shaman-Restoration | 100.0 | -4.10 | 10 | 7.10 | 2 | Primal Echo 15, Primal Echo 15, Searing Magma 15, Searing Magma 15, Primal Echo 51, Searing Magma 15, Searing Magma 15, Primal Echo 15 |  |
| log | 1198.5 | stairs and causeway 2: stand | Rogue-Subtlety | 100.0 | -1.29 | 14 | 8.94 | 4 | Searing Magma 11, Primal Echo 33, Searing Magma 11, Primal Echo 17, Searing Magma 13, Primal Echo 10, Searing Magma 11, Searing Magma 8 | -7.3 Riptide on another, -6.2 Chain Heal on another, -4.9 Healing Stream Totem, -4.9 Chain Heal on another, -3.9 Unleash Life on another, -2.7 broken cast |
| zbf ak | 1061.8 | Sentinel of Winter: boss | Warrior-Arms | 100.0 | -16.9 | 1 | 0.00 | - | swing 117 | -3.0 Nature's Swiftness on another, -2.8 Surging Totem, -2.0 Healing Stream Totem, -1.0 Healing Stream Totem |


## Shaman-Restoration, log 27915621: how full the healer keeps its party; every cell log / ours over 9 keys

- source: in combat: a blow by or on the party, gaps up to 5 s closed; % of maximum health
- source: a log's health stands between its events, ours is sampled twice a second and at every hit and heal

### Member seconds in combat

| part | role | member s a key | at 99 % and more | under 90 % | under 70 % | under 50 % |
|---|---|---|---|---|---|---|
| all | tank | 1455 / 1617 | 61 / 71 | 19 / 13 | 4.0 / 1.7 | 0.7 / 0.2 |
| all | healer | 1451 / 1616 | 55 / 66 | 32 / 21 | 10 / 7.3 | 1.7 / 1.6 |
| all | dps | 4350 / 4814 | 67 / 72 | 24 / 19 | 8.8 / 6.5 | 2.1 / 1.6 |
| first gather: draw | tank | 13 / 16 | 81 / 73 | 3.8 / 11 | 0.0 / 1.0 | 0.0 / 0.0 |
| first gather: draw | healer | 13 / 16 | 79 / 73 | 21 / 13 | 5.7 / 3.7 | 0.0 / 0.5 |
| first gather: draw | dps | 40 / 49 | 86 / 81 | 14 / 13 | 0.0 / 1.1 | 0.0 / 0.0 |
| first gather: stand | tank | 68 / 68 | 51 / 76 | 28 / 14 | 4.1 / 1.7 | 0.0 / 0.2 |
| first gather: stand | healer | 68 / 68 | 31 / 51 | 57 / 34 | 13 / 11 | 0.0 / 2.6 |
| first gather: stand | dps | 203 / 203 | 59 / 73 | 31 / 18 | 11 / 2.3 | 2.1 / 0.1 |
| first gather: walk | tank | 0.2 / 2.6 | 100 / 100 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| first gather: walk | healer | 0.2 / 2.6 | 100 / 100 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| first gather: walk | dps | 0.8 / 7.8 | 100 / 48 | 0.0 / 46 | 0.0 / 26 | 0.0 / 8.2 |
| second gather: draw | tank | 12 / 22 | 33 / 70 | 29 / 18 | 0.0 / 1.1 | 0.0 / 0.0 |
| second gather: draw | healer | 12 / 22 | 92 / 61 | 0.0 / 37 | 0.0 / 20 | 0.0 / 8.5 |
| second gather: draw | dps | 37 / 67 | 100 / 70 | 0.0 / 24 | 0.0 / 11 | 0.0 / 2.6 |
| second gather: stand | tank | 82 / 73 | 76 / 80 | 16 / 8.7 | 8.6 / 0.6 | 4.0 / 0.0 |
| second gather: stand | healer | 82 / 73 | 48 / 72 | 43 / 20 | 9.2 / 4.3 | 0.9 / 0.7 |
| second gather: stand | dps | 244 / 218 | 68 / 71 | 27 / 20 | 12 / 5.6 | 2.8 / 0.8 |
| second gather: walk | tank | 0.8 / 20 | 100 / 83 | 0.0 / 4.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| second gather: walk | healer | 0.8 / 20 | 100 / 81 | 0.0 / 13 | 0.0 / 4.5 | 0.0 / 1.0 |
| second gather: walk | dps | 2.2 / 61 | 100 / 86 | 0.0 / 11 | 0.0 / 4.1 | 0.0 / 0.4 |
| third gather: draw | tank | 27 / 37 | 76 / 67 | 16 / 13 | 0.0 / 0.3 | 0.0 / 0.0 |
| third gather: draw | healer | 27 / 37 | 93 / 75 | 1.8 / 17 | 0.0 / 7.2 | 0.0 / 0.8 |
| third gather: draw | dps | 82 / 110 | 91 / 80 | 6.4 / 13 | 0.3 / 4.5 | 0.0 / 1.2 |
| third gather: stand | tank | 58 / 0.0 | 60 / - | 19 / - | 7.0 / - | 0.0 / - |
| third gather: stand | healer | 58 / 0.0 | 55 / - | 35 / - | 15 / - | 5.2 / - |
| third gather: stand | dps | 169 / 0.0 | 65 / - | 27 / - | 9.3 / - | 2.5 / - |
| The Hoardmonger: boss | tank | 176 / 213 | 60 / 59 | 21 / 18 | 1.3 / 1.5 | 0.0 / 0.1 |
| The Hoardmonger: boss | healer | 176 / 213 | 36 / 47 | 50 / 40 | 24 / 21 | 3.5 / 4.9 |
| The Hoardmonger: boss | dps | 530 / 640 | 51 / 53 | 39 / 37 | 16 / 17 | 1.3 / 4.5 |
| walk to the valley: walk | tank | 0.8 / 0.6 | 100 / 100 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| walk to the valley: walk | healer | 0.8 / 0.6 | 100 / 100 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| walk to the valley: walk | dps | 2.2 / 1.9 | 100 / 99 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| valley: draw | tank | 8.0 / 8.8 | 91 / 73 | 0.0 / 20 | 0.0 / 1.6 | 0.0 / 0.0 |
| valley: draw | healer | 8.0 / 8.8 | 100 / 98 | 0.0 / 0.6 | 0.0 / 0.0 | 0.0 / 0.0 |
| valley: draw | dps | 24 / 26 | 100 / 98 | 0.0 / 1.7 | 0.0 / 0.0 | 0.0 / 0.0 |
| valley: stand | tank | 88 / 101 | 47 / 61 | 29 / 24 | 9.3 / 4.8 | 0.6 / 0.3 |
| valley: stand | healer | 88 / 100 | 55 / 65 | 30 / 21 | 12 / 4.4 | 3.7 / 0.2 |
| valley: stand | dps | 265 / 303 | 70 / 79 | 23 / 13 | 6.9 / 2.6 | 2.2 / 0.5 |
| valley: walk | tank | 1.2 / 0.7 | 100 / 100 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| valley: walk | healer | 1.2 / 0.7 | 100 / 100 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| valley: walk | dps | 3.8 / 2.2 | 100 / 100 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| snow field: draw | tank | 39 / 54 | 49 / 54 | 40 / 27 | 24 / 6.0 | 1.9 / 1.2 |
| snow field: draw | healer | 39 / 54 | 88 / 80 | 7.7 / 9.2 | 0.0 / 0.2 | 0.0 / 0.0 |
| snow field: draw | dps | 117 / 161 | 89 / 87 | 7.3 / 5.6 | 1.1 / 0.2 | 0.0 / 0.0 |
| snow field: stand | tank | 77 / 64 | 58 / 70 | 26 / 15 | 4.2 / 2.7 | 1.0 / 0.5 |
| snow field: stand | healer | 77 / 64 | 52 / 65 | 27 / 5.5 | 1.6 / 0.0 | 0.0 / 0.0 |
| snow field: stand | dps | 230 / 193 | 83 / 79 | 7.2 / 7.2 | 1.2 / 0.3 | 0.1 / 0.0 |
| snow field: walk | tank | 0.8 / 0.8 | 100 / 100 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| snow field: walk | healer | 0.8 / 0.8 | 100 / 100 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| snow field: walk | dps | 2.2 / 2.2 | 100 / 100 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| ridge: draw | tank | 12 / 33 | 17 / 70 | 72 / 13 | 30 / 3.8 | 4.3 / 0.6 |
| ridge: draw | healer | 12 / 33 | 100 / 78 | 0.0 / 9.8 | 0.0 / 0.3 | 0.0 / 0.0 |
| ridge: draw | dps | 34 / 100 | 100 / 81 | 0.0 / 6.5 | 0.0 / 0.6 | 0.0 / 0.0 |
| ridge: stand | tank | 209 / 144 | 53 / 67 | 22 / 14 | 4.2 / 4.1 | 1.0 / 0.8 |
| ridge: stand | healer | 209 / 144 | 33 / 38 | 44 / 33 | 11 / 6.2 | 1.4 / 0.9 |
| ridge: stand | dps | 627 / 403 | 49 / 46 | 27 / 32 | 5.7 / 8.3 | 1.0 / 2.2 |
| Sentinel of Winter: boss | tank | 129 / 220 | 61 / 78 | 9.1 / 7.2 | 0.4 / 0.3 | 0.0 / 0.0 |
| Sentinel of Winter: boss | healer | 129 / 220 | 76 / 77 | 12 / 14 | 2.3 / 1.2 | 0.0 / 0.1 |
| Sentinel of Winter: boss | dps | 386 / 661 | 74 / 81 | 19 / 12 | 5.0 / 2.7 | 1.4 / 0.2 |
| walk to the stairs: walk | tank | 1.0 / 20 | 50 / 63 | 0.0 / 16 | 0.0 / 0.6 | 0.0 / 0.0 |
| walk to the stairs: walk | healer | 1.0 / 20 | 100 / 85 | 0.0 / 6.1 | 0.0 / 1.0 | 0.0 / 0.0 |
| walk to the stairs: walk | dps | 3.0 / 59 | 100 / 90 | 0.0 / 4.6 | 0.0 / 0.7 | 0.0 / 0.0 |
| stairs and causeway 2: draw | tank | 28 / 5.5 | 74 / 44 | 5.3 / 43 | 0.0 / 17 | 0.0 / 3.0 |
| stairs and causeway 2: draw | healer | 28 / 5.5 | 74 / 99 | 17 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| stairs and causeway 2: draw | dps | 85 / 16 | 87 / 100 | 5.6 / 0.2 | 0.0 / 0.0 | 0.0 / 0.0 |
| stairs and causeway 2: stand | tank | 94 / 82 | 43 / 65 | 24 / 13 | 5.3 / 1.8 | 0.5 / 0.0 |
| stairs and causeway 2: stand | healer | 94 / 82 | 49 / 56 | 35 / 30 | 11 / 13 | 2.4 / 2.3 |
| stairs and causeway 2: stand | dps | 283 / 247 | 59 / 64 | 34 / 23 | 18 / 6.5 | 4.0 / 0.9 |
| stairs and causeway 2: walk | tank | 6.0 / 0.8 | 38 / 100 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| stairs and causeway 2: walk | healer | 6.0 / 0.8 | 100 / 79 | 0.0 / 6.9 | 0.0 / 6.9 | 0.0 / 0.0 |
| stairs and causeway 2: walk | dps | 18 / 2.4 | 97 / 93 | 0.0 / 4.6 | 0.0 / 0.0 | 0.0 / 0.0 |
| Loa Speaker Nanea: stand | tank | 67 / 42 | 82 / 90 | 4.9 / 1.6 | 0.0 / 0.0 | 0.0 / 0.0 |
| Loa Speaker Nanea: stand | healer | 63 / 42 | 69 / 60 | 23 / 32 | 9.1 / 18 | 0.8 / 4.9 |
| Loa Speaker Nanea: stand | dps | 200 / 120 | 58 / 65 | 33 / 29 | 19 / 16 | 8.7 / 6.4 |
| Loa Speaker Nanea: walk | tank | 9.5 / 18 | 2.6 / 81 | 50 / 14 | 0.0 / 0.0 | 0.0 / 0.0 |
| Loa Speaker Nanea: walk | healer | 9.5 / 18 | 100 / 91 | 0.0 / 5.5 | 0.0 / 1.2 | 0.0 / 0.0 |
| Loa Speaker Nanea: walk | dps | 28 / 53 | 86 / 94 | 5.3 / 4.7 | 0.0 / 2.0 | 0.0 / 0.9 |
| Nalorakk: boss | tank | 106 / 130 | 91 / 89 | 5.2 / 5.4 | 0.0 / 0.2 | 0.0 / 0.0 |
| Nalorakk: boss | healer | 106 / 130 | 57 / 73 | 35 / 21 | 7.1 / 7.5 | 0.5 / 1.7 |
| Nalorakk: boss | dps | 317 / 389 | 65 / 65 | 29 / 27 | 11 / 11 | 4.8 / 3.0 |
| ridge: walk | tank | 0.0 / 14 | - / 53 | - / 20 | - / 2.6 | - / 0.0 |
| ridge: walk | healer | 0.0 / 14 | - / 82 | - / 5.2 | - / 0.0 | - / 0.0 |
| ridge: walk | dps | 0.0 / 42 | - / 84 | - / 5.3 | - / 0.4 | - / 0.0 |
| Loa Speaker Nanea: draw | tank | 1.0 / 25 | 100 / 92 | 0.0 / 2.4 | 0.0 / 0.0 | 0.0 / 0.0 |
| Loa Speaker Nanea: draw | healer | 1.0 / 25 | 100 / 83 | 0.0 / 12 | 0.0 / 6.3 | 0.0 / 1.2 |
| Loa Speaker Nanea: draw | dps | 3.0 / 76 | 100 / 83 | 0.0 / 14 | 0.0 / 5.9 | 0.0 / 1.2 |
| Nalorakk's pack: draw | tank | 15 / 17 | 78 / 94 | 15 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| Nalorakk's pack: draw | healer | 15 / 17 | 100 / 98 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 |
| Nalorakk's pack: draw | dps | 44 / 50 | 100 / 99 | 0.0 / 1.1 | 0.0 / 0.0 | 0.0 / 0.0 |
| Nalorakk's pack: stand | tank | 126 / 95 | 65 / 66 | 18 / 13 | 2.4 / 0.7 | 2.0 / 0.1 |
| Nalorakk's pack: stand | healer | 126 / 95 | 62 / 78 | 29 / 16 | 14 / 5.8 | 3.6 / 1.7 |
| Nalorakk's pack: stand | dps | 366 / 285 | 77 / 78 | 18 / 17 | 7.6 / 6.6 | 2.7 / 2.0 |

### Health taken and given, % of a member's health a second of combat

| part | s a key | taken | by the healer | its overheal | by others | healer's share of what is taken |
|---|---|---|---|---|---|---|
| all | 1455 / 1617 | 22 / 18 | 13 / 11 | 7.8 / 12 | 9.2 / 7.6 | 58 / 59 |
| first gather: draw | 13 / 16 | 6.6 / 8.0 | 1.1 / 4.9 | 0.0 / 8.1 | 0.3 / 1.4 | 17 / 61 |
| first gather: stand | 68 / 68 | 38 / 28 | 18 / 15 | 11 / 15 | 21 / 14 | 47 / 52 |
| first gather: walk | 0.2 / 2.6 | 83 / 22 | 170 / 16 | 190 / 18 | 5.1 / 5.0 | 205 / 71 |
| second gather: draw | 12 / 22 | 5.4 / 19 | 0.3 / 11 | 2.0 / 6.9 | 3.6 / 7.8 | 6.0 / 60 |
| second gather: stand | 82 / 73 | 31 / 21 | 17 / 11 | 12 / 13 | 14 / 10 | 55 / 54 |
| second gather: walk | 0.8 / 20 | 0.0 / 9.0 | 9.1 / 6.6 | 45 / 14 | 5.7 / 2.6 | - / 73 |
| third gather: draw | 27 / 37 | 3.8 / 16 | 1.3 / 8.6 | 3.7 / 10 | 2.3 / 6.9 | 33 / 54 |
| third gather: stand | 58 / 0.0 | 25 / - | 12 / - | 6.9 / - | 12 / - | 48 / - |
| The Hoardmonger: boss | 176 / 213 | 29 / 27 | 21 / 17 | 6.5 / 9.2 | 8.8 / 10 | 74 / 62 |
| walk to the valley: walk | 0.8 / 0.6 | 0.0 / 11 | 11 / 35 | 197 / 82 | 2.2 / 6.3 | - / 315 |
| valley: draw | 8.0 / 8.8 | 0.8 / 4.7 | 0.2 / 1.3 | 1.7 / 8.3 | 0.6 / 1.8 | 23 / 27 |
| valley: stand | 88 / 101 | 28 / 22 | 15 / 11 | 8.5 / 13 | 14 / 11 | 52 / 50 |
| valley: walk | 1.2 / 0.7 | 3.5 / 2.6 | 0.0 / 11 | 50 / 66 | 3.5 / 2.1 | 0.0 / 438 |
| snow field: draw | 39 / 54 | 9.8 / 13 | 3.3 / 6.1 | 3.8 / 10 | 6.7 / 6.4 | 34 / 48 |
| snow field: stand | 77 / 64 | 18 / 15 | 5.0 / 6.7 | 10.0 / 15 | 14 / 9.0 | 27 / 45 |
| snow field: walk | 0.8 / 0.8 | 0.0 / 0.2 | 1.6 / 3.9 | 130 / 70 | 0.5 / 1.4 | - / 2374 |
| ridge: draw | 12 / 33 | 8.6 / 11 | 0.3 / 5.6 | 0.3 / 11 | 4.6 / 5.3 | 4.0 / 49 |
| ridge: stand | 209 / 144 | 26 / 26 | 15 / 15 | 6.4 / 8.9 | 11 / 11 | 58 / 59 |
| Sentinel of Winter: boss | 129 / 220 | 12 / 11 | 9.1 / 7.3 | 7.3 / 11 | 3.7 / 3.8 | 73 / 68 |
| walk to the stairs: walk | 1.0 / 20 | 43 / 12 | 3.2 / 7.0 | 51 / 16 | 32 / 5.2 | 7.4 / 61 |
| stairs and causeway 2: draw | 28 / 5.5 | 10 / 17 | 2.1 / 5.7 | 5.8 / 13 | 8.0 / 9.9 | 20 / 34 |
| stairs and causeway 2: stand | 94 / 82 | 27 / 26 | 18 / 15 | 8.1 / 12 | 9.8 / 12 | 66 / 57 |
| stairs and causeway 2: walk | 6.0 / 0.8 | 0.0 / 14 | 0.7 / 17 | 6.5 / 55 | 0.2 / 2.0 | - / 122 |
| Loa Speaker Nanea: stand | 67 / 42 | 21 / 17 | 12 / 12 | 7.9 / 11 | 6.5 / 4.1 | 60 / 72 |
| Loa Speaker Nanea: walk | 9.5 / 18 | 1.1 / 0.0 | 1.9 / 1.5 | 4.3 / 2.7 | 0.4 / 1.0 | 173 / - |
| Nalorakk: boss | 106 / 130 | 17 / 17 | 13 / 12 | 11 / 13 | 4.9 / 5.6 | 73 / 70 |
| ridge: walk | 0.0 / 14 | - / 8.9 | - / 5.4 | - / 7.9 | - / 5.2 | - / 61 |
| Loa Speaker Nanea: draw | 1.0 / 25 | 0.0 / 13 | 0.0 / 8.5 | 1.2 / 17 | 0.0 / 3.3 | - / 65 |
| Nalorakk's pack: draw | 15 / 17 | 0.0 / 0.5 | 0.1 / 0.5 | 6.0 / 5.9 | 0.7 / 0.1 | - / 95 |
| Nalorakk's pack: stand | 126 / 95 | 16 / 15 | 8.1 / 9.2 | 6.6 / 14 | 7.2 / 6.3 | 50 / 60 |

### From a hit under 80 % until 95 % again

| part | role | times a key | s, middle | s, 90 % | by the healer % | by itself % | by others % |
|---|---|---|---|---|---|---|---|
| all | tank | 79 / 65 | 1.7 / 1.7 | 6.0 / 5.4 | 28 / 36 | 70 / 63 | 2.6 / 1.2 |
| all | healer | 82 / 76 | 4.5 / 2.9 | 13 / 9.4 | 0.0 / 0.0 | 85 / 91 | 15 / 9.2 |
| all | dps | 256 / 238 | 3.0 / 2.4 | 8.8 / 8.1 | 61 / 58 | 31 / 35 | 7.8 / 6.9 |
| first gather: draw | tank | 0.0 / 0.3 | - / 4.5 | - / 5.4 | 0.0 / 37 | 0.0 / 63 | 0.0 / 0.0 |
| first gather: draw | healer | 1.0 / 0.3 | 5.7 / 4.7 | 5.7 / 5.4 | 0.0 / 0.0 | 100 / 96 | 0.0 / 3.7 |
| first gather: draw | dps | 1.0 / 1.6 | 8.6 / 4.1 | 8.6 / 11 | 88 / 83 | 12 / 17 | 0.0 / 0.0 |
| first gather: stand | tank | 5.0 / 3.2 | 1.3 / 1.6 | 5.7 / 3.6 | 27 / 28 | 65 / 70 | 7.4 / 1.2 |
| first gather: stand | healer | 10 / 5.8 | 1.9 / 1.8 | 13 / 7.3 | 0.0 / 0.0 | 63 / 90 | 37 / 10 |
| first gather: stand | dps | 32 / 15 | 0.9 / 0.9 | 4.7 / 5.4 | 43 / 47 | 50 / 49 | 6.3 / 3.8 |
| first gather: walk | dps | 0.0 / 0.2 | - / 6.6 | - / 7.3 | 0.0 / 46 | 0.0 / 39 | 0.0 / 15 |
| second gather: draw | tank | 2.0 / 1.3 | 2.5 / 2.4 | 4.0 / 6.7 | 5.7 / 16 | 94 / 83 | 0.7 / 0.4 |
| second gather: draw | healer | 0.0 / 0.9 | - / 7.1 | - / 35 | 0.0 / 0.0 | 0.0 / 96 | 0.0 / 4.4 |
| second gather: draw | dps | 0.0 / 3.1 | - / 2.2 | - / 13 | 0.0 / 53 | 0.0 / 43 | 0.0 / 4.2 |
| second gather: stand | tank | 3.0 / 1.4 | 0.5 / 2.0 | 7.0 / 4.7 | 24 / 27 | 76 / 70 | 0.0 / 3.5 |
| second gather: stand | healer | 10 / 3.3 | 1.2 / 1.8 | 7.8 / 6.9 | 0.0 / 0.0 | 85 / 84 | 15 / 16 |
| second gather: stand | dps | 14 / 15 | 2.0 / 1.2 | 13 / 5.5 | 60 / 51 | 36 / 40 | 3.9 / 9.3 |
| second gather: walk | tank | 0.0 / 0.3 | - / 1.0 | - / 2.0 | 0.0 / 45 | 0.0 / 55 | 0.0 / 0.0 |
| second gather: walk | healer | 0.0 / 0.7 | - / 2.5 | - / 5.2 | 0.0 / 0.0 | 0.0 / 98 | 0.0 / 2.4 |
| second gather: walk | dps | 0.0 / 1.7 | - / 3.7 | - / 13 | 0.0 / 68 | 0.0 / 29 | 0.0 / 3.2 |
| third gather: draw | tank | 1.0 / 1.7 | 2.5 / 2.3 | 2.5 / 3.2 | 3.6 / 44 | 96 / 56 | 0.0 / 0.2 |
| third gather: draw | healer | 0.0 / 1.4 | - / 4.2 | - / 7.7 | 0.0 / 0.0 | 0.0 / 77 | 0.0 / 23 |
| third gather: draw | dps | 1.0 / 5.4 | 3.9 / 2.2 | 3.9 / 5.9 | 59 / 54 | 41 / 36 | 0.0 / 9.9 |
| third gather: stand | tank | 2.0 / 0.0 | 3.6 / - | 6.9 / - | 23 / 0.0 | 77 / 0.0 | 0.0 / 0.0 |
| third gather: stand | healer | 3.0 / 0.0 | 13 / - | 14 / - | 0.0 / 0.0 | 83 / 0.0 | 17 / 0.0 |
| third gather: stand | dps | 11 / 0.0 | 2.7 / - | 6.9 / - | 47 / 0.0 | 42 / 0.0 | 11 / 0.0 |
| The Hoardmonger: boss | tank | 12 / 11 | 1.6 / 1.6 | 3.8 / 5.5 | 39 / 36 | 61 / 62 | 0.2 / 2.0 |
| The Hoardmonger: boss | healer | 11 / 15 | 5.8 / 4.7 | 12 / 13 | 0.0 / 0.0 | 90 / 91 | 10 / 9.0 |
| The Hoardmonger: boss | dps | 34 / 43 | 5.1 / 4.1 | 12 / 13 | 73 / 59 | 21 / 34 | 6.8 / 7.6 |
| valley: draw | tank | 0.0 / 0.6 | - / 4.8 | - / 7.0 | 0.0 / 32 | 0.0 / 68 | 0.0 / 0.0 |
| valley: draw | dps | 0.0 / 0.1 | - / 4.5 | - / 4.5 | 0.0 / 66 | 0.0 / 34 | 0.0 / 0.0 |
| valley: stand | tank | 8.0 / 9.6 | 3.0 / 1.4 | 6.8 / 5.1 | 37 / 36 | 63 / 64 | 0.3 / 0.5 |
| valley: stand | healer | 3.0 / 5.4 | 6.5 / 2.3 | 8.1 / 6.7 | 0.0 / 0.0 | 88 / 92 | 12 / 7.9 |
| valley: stand | dps | 23 / 14 | 1.8 / 1.2 | 5.9 / 3.9 | 51 / 48 | 35 / 44 | 14 / 7.6 |
| snow field: draw | tank | 3.0 / 3.4 | 5.1 / 3.1 | 9.4 / 9.0 | 13 / 33 | 82 / 66 | 4.6 / 1.1 |
| snow field: draw | healer | 1.0 / 1.4 | 2.5 / 2.5 | 2.5 / 4.4 | 0.0 / 0.0 | 100 / 91 | 0.0 / 9.0 |
| snow field: draw | dps | 2.0 / 2.4 | 3.2 / 1.6 | 3.4 / 3.0 | 79 / 64 | 14 / 29 | 6.6 / 6.7 |
| snow field: stand | tank | 10 / 2.4 | 1.1 / 1.9 | 6.3 / 4.8 | 13 / 34 | 83 / 66 | 4.4 / 0.5 |
| snow field: stand | healer | 2.0 / 1.1 | 6.6 / 1.1 | 13 / 2.1 | 0.0 / 0.0 | 92 / 80 | 8.3 / 20 |
| snow field: stand | dps | 7.0 / 5.3 | 1.5 / 1.0 | 4.0 / 3.0 | 26 / 36 | 71 / 55 | 3.1 / 9.2 |
| ridge: draw | tank | 2.0 / 1.9 | 6.9 / 1.7 | 8.8 / 4.5 | 6.9 / 36 | 93 / 64 | 0.0 / 0.0 |
| ridge: draw | healer | 0.0 / 1.0 | - / 3.9 | - / 11 | 0.0 / 0.0 | 0.0 / 95 | 0.0 / 4.7 |
| ridge: draw | dps | 0.0 / 2.1 | - / 1.4 | - / 9.2 | 0.0 / 60 | 0.0 / 34 | 0.0 / 6.0 |
| ridge: stand | tank | 11 / 5.8 | 1.9 / 2.0 | 2.8 / 6.4 | 46 / 34 | 52 / 65 | 1.9 / 1.3 |
| ridge: stand | healer | 9.0 / 8.0 | 11 / 1.9 | 16 / 9.6 | 0.0 / 0.0 | 88 / 93 | 12 / 6.9 |
| ridge: stand | dps | 35 / 27 | 3.3 / 1.8 | 9.0 / 9.4 | 64 / 58 | 29 / 34 | 6.9 / 7.5 |
| Sentinel of Winter: boss | tank | 3.0 / 5.3 | 0.5 / 1.3 | 4.0 / 4.1 | 30 / 51 | 66 / 45 | 4.0 / 3.9 |
| Sentinel of Winter: boss | healer | 2.0 / 8.4 | 4.1 / 2.3 | 6.3 / 5.6 | 0.0 / 0.0 | 88 / 92 | 12 / 8.0 |
| Sentinel of Winter: boss | dps | 16 / 22 | 4.3 / 3.1 | 7.8 / 6.2 | 76 / 63 | 18 / 30 | 5.4 / 6.2 |
| walk to the stairs: walk | tank | 0.0 / 1.0 | - / 1.1 | - / 3.9 | 0.0 / 42 | 0.0 / 53 | 0.0 / 5.4 |
| walk to the stairs: walk | healer | 0.0 / 0.7 | - / 1.2 | - / 3.2 | 0.0 / 0.0 | 0.0 / 77 | 0.0 / 23 |
| walk to the stairs: walk | dps | 0.0 / 1.2 | - / 1.8 | - / 2.8 | 0.0 / 70 | 0.0 / 23 | 0.0 / 6.3 |
| stairs and causeway 2: draw | tank | 0.0 / 1.7 | - / 1.5 | - / 3.0 | 0.0 / 37 | 0.0 / 63 | 0.0 / 0.0 |
| stairs and causeway 2: draw | healer | 1.0 / 0.0 | 2.4 / - | 2.4 / - | 0.0 / 0.0 | 53 / 0.0 | 47 / 0.0 |
| stairs and causeway 2: draw | dps | 2.0 / 0.0 | 2.0 / - | 2.7 / - | 20 / 0.0 | 34 / 0.0 | 46 / 0.0 |
| stairs and causeway 2: stand | tank | 7.0 / 2.6 | 1.5 / 1.9 | 5.9 / 6.0 | 50 / 35 | 50 / 64 | 0.0 / 0.1 |
| stairs and causeway 2: stand | healer | 6.0 / 5.7 | 5.8 / 3.9 | 14 / 8.4 | 0.0 / 0.0 | 97 / 88 | 3.2 / 12 |
| stairs and causeway 2: stand | dps | 19 / 17 | 5.5 / 2.0 | 11 / 6.4 | 60 / 53 | 35 / 42 | 4.6 / 5.7 |
| Loa Speaker Nanea: stand | tank | 3.0 / 0.0 | 0.2 / - | 0.3 / - | 41 / 0.0 | 53 / 0.0 | 6.1 / 0.0 |
| Loa Speaker Nanea: stand | healer | 3.0 / 2.2 | 10 / 4.8 | 11 / 12 | 0.0 / 0.0 | 92 / 93 | 7.7 / 6.6 |
| Loa Speaker Nanea: stand | dps | 17 / 6.3 | 2.4 / 3.9 | 14 / 11 | 63 / 70 | 26 / 27 | 10 / 3.7 |
| Loa Speaker Nanea: walk | tank | 1.0 / 0.6 | 3.2 / 7.0 | 3.2 / 8.1 | 10 / 54 | 90 / 46 | 0.0 / 0.0 |
| Nalorakk: boss | tank | 2.0 / 3.4 | 2.2 / 1.1 | 3.4 / 2.3 | 45 / 47 | 55 / 52 | 0.0 / 0.7 |
| Nalorakk: boss | healer | 12 / 7.2 | 3.8 / 3.4 | 5.8 / 7.4 | 0.0 / 0.0 | 88 / 93 | 12 / 6.7 |
| Nalorakk: boss | dps | 21 / 30 | 4.4 / 3.1 | 6.8 / 6.3 | 67 / 67 | 25 / 26 | 7.7 / 7.3 |
| ridge: walk | tank | 0.0 / 0.8 | - / 0.8 | - / 5.2 | 0.0 / 43 | 0.0 / 57 | 0.0 / 0.0 |
| ridge: walk | dps | 0.0 / 0.7 | - / 2.1 | - / 4.1 | 0.0 / 50 | 0.0 / 44 | 0.0 / 5.9 |
| Loa Speaker Nanea: draw | healer | 0.0 / 1.1 | - / 4.2 | - / 13 | 0.0 / 0.0 | 0.0 / 95 | 0.0 / 5.0 |
| Loa Speaker Nanea: draw | dps | 0.0 / 4.4 | - / 2.4 | - / 12 | 0.0 / 72 | 0.0 / 20 | 0.0 / 8.2 |
| Nalorakk's pack: draw | healer | 0.0 / 0.1 | - / 0.2 | - / 0.2 | 0.0 / 0.0 | 0.0 / 100 | 0.0 / 0.0 |
| Nalorakk's pack: draw | dps | 0.0 / 0.1 | - / 6.4 | - / 6.4 | 0.0 / 100 | 0.0 / 0.0 | 0.0 / 0.0 |
| Nalorakk's pack: stand | tank | 4.0 / 3.3 | 2.4 / 1.9 | 4.2 / 5.3 | 16 / 37 | 72 / 61 | 13 / 2.2 |
| Nalorakk's pack: stand | healer | 8.0 / 4.9 | 4.6 / 3.3 | 11 / 7.4 | 0.0 / 0.0 | 77 / 91 | 23 / 9.1 |
| Nalorakk's pack: stand | dps | 21 / 16 | 3.6 / 2.9 | 5.7 / 6.2 | 56 / 60 | 30 / 33 | 14 / 6.9 |

### What the healer does, % of the seconds in combat

| part | the party | s a key | heal | damage | other cast | broken cast | nothing, moving | nothing, standing |
|---|---|---|---|---|---|---|---|---|
| all | every second | 1451 / 1616 | 42 / 50 | 23 / 21 | 12 / 12 | 2.9 / 1.1 | 9.2 / 7.6 | 10 / 8.1 |
| all | all at 90 and more | 624 / 925 | 25 / 39 | 35 / 31 | 13 / 10 | 3.8 / 1.1 | 12 / 9.3 | 13 / 9.5 |
| all | lowest 70 to 90 | 470 / 433 | 47 / 62 | 20 / 12 | 13 / 13 | 2.5 / 0.7 | 8.1 / 5.9 | 9.5 / 6.2 |
| all | lowest 50 to 70 | 264 / 184 | 67 / 73 | 7.1 / 1.8 | 11 / 13 | 1.6 / 1.5 | 6.4 / 4.2 | 7.1 / 6.3 |
| all | lowest under 50 | 93 / 74 | 63 / 68 | 9.9 / 0.1 | 13 / 19 | 2.7 / 2.4 | 6.2 / 5.6 | 5.1 / 5.4 |
| first gather: draw | every second | 13 / 16 | 5.7 / 38 | 0.0 / 6.5 | 15 / 13 | 0.0 / 0.7 | 9.4 / 37 | 70 / 4.6 |
| first gather: stand | every second | 68 / 68 | 70 / 69 | 3.3 / 9.1 | 11 / 13 | 8.1 / 1.0 | 3.7 / 2.5 | 3.7 / 4.8 |
| first gather: walk | every second | 0.2 / 2.6 | 0.0 / 44 | 0.0 / 0.0 | 0.0 / 20 | 0.0 / 5.3 | 100 / 18 | 0.0 / 13 |
| second gather: draw | every second | 12 / 22 | 0.0 / 56 | 0.0 / 2.0 | 0.0 / 13 | 0.0 / 0.0 | 80 / 25 | 20 / 4.0 |
| second gather: stand | every second | 82 / 73 | 63 / 59 | 11 / 20 | 14 / 10 | 0.9 / 0.9 | 5.8 / 2.7 | 5.5 / 7.4 |
| second gather: walk | every second | 0.8 / 20 | 0.0 / 46 | 0.0 / 30 | 0.0 / 13 | 0.0 / 0.4 | 100 / 4.9 | 0.0 / 5.2 |
| third gather: draw | every second | 27 / 37 | 27 / 45 | 17 / 26 | 10 / 10 | 0.0 / 1.4 | 39 / 8.5 | 6.4 / 9.8 |
| third gather: stand | every second | 58 / 0.0 | 45 / - | 29 / - | 12 / - | 2.6 / - | 10 / - | 1.7 / - |
| The Hoardmonger: boss | every second | 176 / 213 | 53 / 63 | 20 / 13 | 12 / 12 | 1.0 / 1.0 | 8.8 / 4.9 | 5.2 / 6.4 |
| walk to the valley: walk | every second | 0.8 / 0.6 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 | 100 / 100 | 0.0 / 0.0 |
| valley: draw | every second | 8.0 / 8.8 | 3.1 / 30 | 0.0 / 1.6 | 0.0 / 22 | 0.0 / 0.0 | 97 / 42 | 0.0 / 3.5 |
| valley: stand | every second | 88 / 100 | 60 / 59 | 12 / 11 | 7.9 / 13 | 7.9 / 1.6 | 4.8 / 5.6 | 6.8 / 11 |
| valley: walk | every second | 1.2 / 0.7 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 35 | 0.0 / 0.0 | 0.0 / 54 | 100 / 12 |
| snow field: draw | every second | 39 / 54 | 13 / 37 | 12 / 17 | 19 / 13 | 3.2 / 0.0 | 10 / 29 | 43 / 4.1 |
| snow field: stand | every second | 77 / 64 | 26 / 37 | 45 / 39 | 17 / 13 | 4.9 / 1.4 | 1.0 / 1.8 | 6.5 / 7.3 |
| snow field: walk | every second | 0.8 / 0.8 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 48 | 100 / 52 |
| ridge: draw | every second | 12 / 33 | 0.0 / 40 | 0.0 / 27 | 22 / 14 | 0.0 / 0.5 | 11 / 12 | 67 / 6.8 |
| ridge: stand | every second | 209 / 144 | 42 / 52 | 27 / 17 | 14 / 14 | 2.6 / 1.0 | 5.4 / 7.4 | 9.4 / 7.8 |
| Sentinel of Winter: boss | every second | 129 / 220 | 32 / 41 | 38 / 36 | 15 / 13 | 3.7 / 1.5 | 7.4 / 2.1 | 4.9 / 6.9 |
| walk to the stairs: walk | every second | 1.0 / 20 | 0.0 / 35 | 0.0 / 43 | 0.0 / 10 | 0.0 / 0.3 | 0.0 / 4.7 | 100 / 7.0 |
| stairs and causeway 2: draw | every second | 28 / 5.5 | 28 / 38 | 45 / 0.0 | 4.4 / 13 | 1.8 / 0.0 | 11 / 41 | 9.7 / 8.1 |
| stairs and causeway 2: stand | every second | 94 / 82 | 49 / 58 | 21 / 19 | 11 / 12 | 2.1 / 0.9 | 10 / 1.9 | 6.6 / 7.9 |
| stairs and causeway 2: walk | every second | 6.0 / 0.8 | 38 / 6.9 | 0.0 / 0.0 | 0.0 / 0.0 | 0.0 / 0.0 | 12 / 86 | 50 / 6.9 |
| Loa Speaker Nanea: stand | every second | 63 / 42 | 44 / 52 | 33 / 28 | 11 / 7.6 | 4.4 / 1.1 | 3.2 / 1.5 | 3.6 / 9.4 |
| Loa Speaker Nanea: walk | every second | 9.5 / 18 | 7.9 / 8.1 | 0.0 / 0.0 | 24 / 10 | 0.0 / 0.9 | 50 / 40 | 18 / 41 |
| Nalorakk: boss | every second | 106 / 130 | 47 / 63 | 26 / 11 | 12 / 9.4 | 2.4 / 1.6 | 6.1 / 4.2 | 6.6 / 11 |
| ridge: walk | every second | 0.0 / 14 | - / 19 | - / 33 | - / 15 | - / 0.0 | - / 19 | - / 14 |
| Loa Speaker Nanea: draw | every second | 1.0 / 25 | 25 / 51 | 0.0 / 30 | 25 / 9.0 | 0.0 / 0.2 | 50 / 1.5 | 0.0 / 8.2 |
| Nalorakk's pack: draw | every second | 15 / 17 | 8.5 / 15 | 0.0 / 1.0 | 0.0 / 12 | 0.0 / 0.0 | 41 / 61 | 51 / 11 |
| Nalorakk's pack: stand | every second | 126 / 95 | 33 / 54 | 27 / 22 | 13 / 10 | 2.2 / 1.8 | 7.4 / 3.3 | 17 / 8.8 |

### At the begin of each cast in combat

| kind | spell | a minute | lowest member, middle | somebody under 90, % | under 70, % | a member under 90 loses 20 and more in 4 s, % | target's health, middle | target at 90 and more, % |
|---|---|---|---|---|---|---|---|---|
| heal | all | 22 / 23 | 71 / 84 | 80 / 62 | 49 / 26 | 55 / 37 | 80 / 88 | 33 / 45 |
| heal | Riptide | 9.7 / 9.3 | 82 / 91 | 64 / 48 | 32 / 17 | 39 / 28 | 88 / 100 | 48 / 61 |
| heal | Healing Wave | 2.0 / 5.5 | 75 / 77 | 81 / 77 | 32 / 37 | 45 / 48 | 80 / 80 | 30 / 28 |
| heal | Chain Heal | 6.3 / 2.8 | 65 / 80 | 92 / 70 | 63 / 30 | 68 / 42 | 73 / 84 | 16 / 39 |
| heal | Healing Stream Totem | 1.4 / 2.8 | 59 / 90 | 97 / 50 | 74 / 16 | 79 / 25 | - / - | - / - |
| heal | Unleash Life | 1.4 / 1.4 | 58 / 75 | 92 / 85 | 69 / 41 | 77 / 60 | 65 / 78 | 7.7 / 20 |
| heal | Stormstream Totem | 1.3 / 1.3 | 60 / 74 | 100 / 74 | 83 / 45 | 81 / 42 | - / - | - / - |
| damage | all | 8.5 / 8.0 | 97 / 100 | 34 / 15 | 6.5 / 1.1 | 15 / 4.5 | - / 91 | - / 54 |
| damage | Chain Lightning | 3.0 / 3.2 | 95 / 100 | 40 / 11 | 6.2 / 0.3 | 22 / 5.5 | - / - | - / - |
| damage | Lava Burst | 2.7 / 2.0 | 99 / 100 | 26 / 12 | 1.4 / 0.7 | 6.8 / 1.4 | - / - | - / - |
| damage | Flame Shock | 1.7 / 1.6 | 95 / 100 | 44 / 16 | 11 / 0.0 | 13 / 3.0 | - / - | - / - |
| damage | Lightning Bolt | 0.7 / 0.7 | 100 / 100 | 11 / 8.1 | 0.0 / 0.0 | 0.0 / 1.6 | - / - | - / - |
| damage | Unstable Felheart Crystal | 0.0 / 0.5 | - / 89 | - / 53 | - / 12 | - / 19 | - / 91 | - / 54 |
| damage | Capacitor Totem | 0.4 / 0.0 | 89 / - | 50 / - | 33 / - | 50 / - | - / - | - / - |

### Other casts of the healer in combat, a minute

| spell | log / ours |
|---|---|
| Surging Totem | 1.9 / 1.8 |
| Totemic Projection | 1.3 / 1.0 |
| Nature's Swiftness | 0.8 / 0.8 |
| Ghost Wolf | 0.8 / 0.7 |
| Purify Spirit | 0.6 / 0.6 |
| Spirit Walk | 0.4 / 0.6 |
| Wind Shear | 0.4 / 0.5 |
| Astral Shift | 0.3 / 0.4 |
| Soulcoiler Ritual Vessel | 0.4 / 0.4 |
| Healing Tide Totem | 0.2 / 0.3 |
| Spirit Link Totem | 0.0 / 0.3 |
| Spiritwalker's Grace | 0.2 / 0.2 |
| Stoneform | 0.0 / 0.2 |
| Heroism | 0.1 / 0.1 |
| Poison Cleansing Totem | 0.0 / 0.1 |
| Earth Elemental | 0.1 / 0.0 |
| Capacitor Totem | 0.0 / 0.0 |
| Skyfury | 0.1 / 0.0 |
| spell 1291791 | 0.0 / 0.0 |
| Sheltered | 0.3 / 0.0 |

### The healer's heals

| spell | heals a minute | % of a member's health a minute | overhealing % |
|---|---|---|---|
| Chain Heal | 49 / 48 | 155 / 104 | 22 / 45 |
| Healing Wave | 3.3 / 6.9 | 26 / 84 | 42 / 32 |
| Riptide | 86 / 85 | 85 / 61 | 45 / 58 |
| Healing Rain | 144 / 132 | 64 / 42 | 54 / 67 |
| Healing Stream Totem | 43 / 65 | 39 / 43 | 25 / 47 |
| Stormstream Totem | 61 / 46 | 56 / 36 | 39 / 52 |
| Tidewaters | 11 / 16 | 27 / 26 | 46 / 63 |
| Rune of Critical Mass | 7.0 / 8.2 | 34 / 23 | 61 / 78 |
| Earthliving Weapon | 114 / 124 | 28 / 24 | 56 / 66 |
| Unleash Life | 1.4 / 1.4 | 26 / 18 | 5.6 / 20 |
| Healing Tide | 6.4 / 7.4 | 20 / 19 | 37 / 48 |
| Stormswell | 4.1 / 2.9 | 42 / 15 | 8.9 / 53 |
| Earth Shield | 17 / 11 | 19 / 16 | 24 / 1.8 |
| Rune of Unleashed Fire | 7.9 / 8.1 | 14 / 14 | 49 / 34 |
| Spirit Link | 0.6 / 2.1 | 6.9 / 12 | 0.0 / 0.0 |
| Nature's Guardian | 0.4 / 0.2 | 14 / 8.8 | 0.0 / 0.0 |

### Deaths and near deaths

| side | what | a key | health before the first blow, middle | of them under 90 | not from full health | all |
|---|---|---|---|---|---|---|
| log | deaths | 3.00 | 100.0 | 0 | 0 | 3 |
| log | under 25 % | 18.0 | 100.0 | 2 | 6 | 18 |
| ours | deaths | 0.89 | 100.0 | 0 | 0 | 8 |
| ours | under 25 % | 8.89 | 100.0 | 6 | 9 | 80 |

### Deaths that full health some seconds before the end would have prevented

| side | 4 s | 2 s | 1 s | 0.3 s | not even then |
|---|---|---|---|---|---|
| log | 1 | 1 | 1 | 1 | 2 |
| ours | 3 | 5 | 5 | 6 | 2 |

### The deaths

| key | s | part | member | health before | lowest from full | blows | over s | lives when full s before | the last blows, % of its health | the healer's casts of the last 8 s |
|---|---|---|---|---|---|---|---|---|---|---|
| log | 274.0 | third gather: stand | Warrior-Arms | 100.0 | -4.60 | 1 | 0.02 | - | Melee 105 | -6.4 broken cast, -5.8 Wind Shear, -5.5 Chain Lightning, -3.9 Riptide on another, -2.7 Chain Lightning, -0.9 Chain Lightning |
| log | 1361.8 | Loa Speaker Nanea: stand | Shaman-Restoration | 100.0 | -2.34 | 10 | 7.54 | 4 | Volatile Flames 11, Volatile Flames 18, Volatile Flames 21, Volatile Flames 21, Volatile Flames 15, Volatile Flames 21, Earthquake 47, Volatile Flames 21 |  |
| log | 1458.8 | Nalorakk's pack: stand | Warrior-Arms | 100.0 | -51.6 | 1 | 0.02 | - | Overwhelming Onslaught 152 | -7.5 Totemic Projection, -7.2 Flame Shock, -6.5 Defensive Stance on another, -5.9 Lava Burst, -3.6 Riptide on another, -1.6 Lava Burst |
| zbf ad | 1429.1 | Loa Speaker Nanea: stand | Priest-Shadow | 100.0 | -32.4 | 8 | 5.79 | 4 | Volatile Flames 5, Volatile Flames 20, Volatile Flames 21, Volatile Flames 21, Volatile Flames 21, Volatile Flames 10, Volatile Flames 12, Earthquake 38 | -7.2 Chain Heal on another, -5.8 Healing Wave on another, -4.1 Riptide on another, -3.5 Soulcoiler Ritual Vessel, -1.4 Riptide on another, -0.1 Surging Totem |
| zbf ah | 1421.2 | Loa Speaker Nanea: stand | Warrior-Arms | 100.0 | -26.5 | 7 | 5.80 | 2 | Volatile Flames 22, Volatile Flames 24, Volatile Flames 24, Volatile Flames 22, Volatile Flames 24, Volatile Flames 22, Earthquake 66 | -6.5 Astral Shift on another, -6.4 Wind Shear, -6.4 Healing Wave on it, -5.4 Riptide on another, -4.7 broken cast, -4.5 broken cast, -4.4 Healing Wave on it, -4.3 broken cast, -3.4 Healing Wave on another, -2.2 Totemic Projection, -2.0 Healing Stream Totem, 0.0 Soulcoiler Ritual Vessel |
| zbg ah | 929.2 | ridge: stand | Priest-Shadow | 100.0 | -57.2 | 4 | 5.67 | - | Glacial Tomb 12, Glacial Tomb 10, Glacial Tomb 17, Pulverize 157 | -7.2 Riptide on another, -5.9 Healing Wave on another, -4.5 Unleash Life on it, -3.1 Riptide on another, -1.7 Healing Wave on it, -0.3 Spirit Link Totem |
| zbg al | 611.2 | valley: stand | Shaman-Restoration | 100.0 | -24.3 | 8 | 4.38 | 0.30 | Razor Dive 16, Razor Dive 16, Razor Dive 11, Razor Dive 17, Earth Bolt 49, Razor Dive 17, Rotten Supplies 17, Earth Bolt 61 |  |
| zbh ad | 1514.1 | Loa Speaker Nanea: stand | Warrior-Arms | 100.0 | -4.96 | 9 | 7.51 | 2 | Volatile Flames 11, Volatile Flames 11, Volatile Flames 18, Volatile Flames 21, Volatile Flames 21, Volatile Flames 22, Earthquake 49, Volatile Flames 27 | -6.9 Surging Totem, -6.0 Unleash Life on it, -4.6 Chain Heal on another, -3.3 Chain Heal on another, -2.7 Riptide on it, -1.3 Healing Wave on another |
| zbh ah | 1589.5 | Loa Speaker Nanea: stand | Warrior-Arms | 100.0 | -21.2 | 8 | 5.00 | 4 | Volatile Flames 22, Volatile Flames 22, Volatile Flames 23, Volatile Flames 21, Volatile Flames 22, Volatile Flames 23, Volatile Flames 23, Volatile Flames 27 | -7.7 Riptide on another, -6.4 Unleash Life on it, -4.9 Chain Heal on another, -3.5 Riptide on it, -2.1 Healing Wave on it, -0.7 Healing Wave on another |
| zbh al | 1024.8 | ridge: stand | Priest-Shadow | 100.0 | -130.5 | 14 | 7.32 | - | Cryo Surge 12, Glacial Tomb 10, Harsh Winter 10, Rumbling Ward 5, Glacial Tomb 16, Harsh Winter 17, Rumbling Ward 10, Pulverize 175 | -7.8 Totemic Projection, -5.9 Unleash Life on another, -5.7 Soulcoiler Ritual Vessel, -4.8 broken cast, -3.7 Purify Spirit, -2.3 Riptide on it, -1.0 Stormstream Totem |
| zbh al | 1024.8 | ridge: stand | Rogue-Assassination | 100.0 | -3.38 | 8 | 7.09 | 4 | Rumbling Ward 14, Glacial Tomb 24, Rumbling Ward 7, Glacial Tomb 21, Rumbling Ward 6, Glacial Tomb 21, Rumbling Ward 7, Glacial Tomb 22 | -7.9 Totemic Projection, -6.0 Unleash Life on another, -5.8 Soulcoiler Ritual Vessel, -4.9 broken cast, -3.8 Purify Spirit, -2.3 Riptide on another, -1.0 Stormstream Totem, -0.0 Spirit Link Totem |


