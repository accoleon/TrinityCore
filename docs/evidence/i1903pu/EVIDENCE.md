# Snowdrift under the Frozen Tempest's eye (The Sentinel of Winter, encounter 3208)

No party run. Logs: the 30 references of `docs/reference/mplus/den-of-nalorakk` with a log, 27 of them with a storm; 57 storms of 3 s and more (285 player storms).
Ours: run 3 of the i1903no telemetry (`no.sqlite`). Fetched log events: `RAW-WINDOWS.md`.

| what | reader | table |
|---|---|---|
| time in a drift per storm, outside ticks, casts | `readers/logs_drift.py` | `tables/logs_drift.txt` |
| drift against the boss, by class | `readers/logs_geometry.py` | `tables/logs_geometry.txt` |
| edges of the drift and the eye, the push, entries, stays outside a storm | `readers/logs_edges.py` | `tables/logs_edges.txt` |
| kills inside a storm | `readers/logs_kill_in_storm.py` | `tables/logs_kill_in_storm.txt` |
| the Glacial Revenant's drift on trash (7 of the 14 logs from +18 up) | `readers/logs_trash_drift.py` (`uv run --with click`) | `tables/logs_trash_drift.txt` |
| our storms | `readers/ours.py` | `tables/ours.txt` |
| the alternation of escape and soak | `readers/snowdrift.py` | `tables/snowdrift.txt`, `tables/window.txt` |

Logged players stand in the drift for the storm: 74 % of the storm's time, 210 of 285 player storms over half of it, no outside tick (1297749)
in 1667 s there against 40 in 599 s beside it, as many casts a minute (72.8 against 70.1). Of the 170 entries from 4.5 s before a storm to its end, 82 are in its cast.

Every one of our 27 recorded outside ticks falls after the boss's death (keys ab and ba, killed inside a storm): the eye outlived the boss and
put the aura on whoever walked out. In the two logged kills inside a storm, the storm and the drifts end with the boss.

`ours.py` counts a drift as 6.5 yd (the recorded build's sphere and the player's reach) and knows only drifts some member had a `ground` row for.

The 42 `escape_again` rows with no soak order (arena walk-in, chase) are all escapes from a Snowdrift: with the `ground_hold` row there is no such escape.

The eye's edge (`tables/logs_edges.txt`, positions by yd from the boss in a storm): under 9.75 yd 714 without the outside aura and none with it;
9.75 to 10.25 yd 11 with, 13 without; from 10.25 yd 72 with, 3 without (10.25 to 11.5 yd, inside a sphere's reach: 30 with, 1 without).
The eye is a 10 yd cylinder, which holds a player by his own position; the bots' soak radius (`bot_encounter_soak`, 10) is measured centre to centre.
