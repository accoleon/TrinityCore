# Item 1716 fire5: Fevered Incantation CheckProc skips SPELL_ATTR2_CANT_CRIT (build 23735eb1be)

Two concurrent raids from `../fire4/wx.stage` (restaged unsuffixed; `--suffix ab` fails because the file's w/x name pairs collapse to one name), encounters 5 and 6, Nek'zali 3470 raid finder.
Kills 164.9 s and 159.4 s (band 156.1-195.2). `after-e5/e6-ref-players.txt/.json`: `telemetry i1716fp encounter N --ref YrXcwT3CxzbGtPQg#1 --players --stage wx.stage`.

Fire bot, before (fire4 e1/e2) -> after (fire5 e5/e6):
| | fire4 e1 | fire4 e2 | fire5 e5 | fire5 e6 | reference |
|---|---|---|---|---|---|
| dps ratio | 0.78 | 0.82 | 0.81 | 0.88 | 1 |
| Fevered Incantation 383811 uptime % | 50.0 | 55.1 | 58.8 | 52.4 | 64.0 |
| Pyroblast per cast | 82888 | 78919 | 71305 | 79473 | 93105 |
