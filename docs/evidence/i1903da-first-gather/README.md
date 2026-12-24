# Den of Nalorakk +24, first gather of the two Brewmaster logs, to 130 s

Eight keys per wave, four on each route: 3010 (log 26019547) and 4010 (log 26582959). The Restoration Shaman is an Orc in every wave.
Creatures are counted by name, in the logs and in ours. A death counts until 130 s.

| | logs | wave 1 (2009d474da7) | wave 2 (99aee6594c8) | wave 3 (e10c68ac2b9) |
|---|---|---|---|---|
| stand begins, median / latest (s) | 31 | 51.4 / 62.2 | 35.8 / 59.1 | 34.0 / 36.9 |
| keys whose stand kept the Outlaw's tag creatures | - | none set | 4 of 8 | 8 of 8 |
| keys with a tank death | 0 | 3 | 4 | 2 |
| keys with no death at all | 2 of 2 | 0 | 3 | 2 |
| keys with 17 creatures dead by 130 s | 2 of 2 (119.8, 121.8 s) | 0 | 1 (127.0 s) | 2 (121.5, 126.5 s) |

Every wave is one build and the keys vary widely; wave 3 against wave 2 is not a proven gain in deaths, only in the stand's time.

- `wave1.txt`, `wave2.txt`, `wave3.txt`: per key and log, the stand, deaths, kills, effigies, damage and healing per 10 s, and the tank's
  health per 10 s from 20 s (least % / mean % / least maximum health in millions).
- `wave3-effigies-deaths.txt`: each Starvation Effigy's place, orders and life; the damage in the 4 s before each death.
- `wave3-cooldowns.txt`: defensive and healing cooldowns, seconds after the stand, beside the logs.
- `blackout-combo.txt`: what ends Blackout Combo 228563 in the logs and in wave 3.
- `readers/`: the scripts (`WOW_ROOT` set, `uv run --with click`), each given the unpacked archive.

`bc.py` names the cast nearest a removal, so a few of our removals beside a Purifying Brew may be a Tiger Palm's.
