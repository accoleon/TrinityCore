# item 674 guide conditions always/money/wmo_area (slice-guidecond674)
- Loader (patched binary): `Bot conditions: loaded 47202 row(s) ... 0 unknown kind(s)`; unpatched binary, same import: `unknown condition kind 'guide/always'` (1 row), `'guide/money'` (1), `'guide/wmo_area'` (35).
- `.bots guide cond 148632 Vpdkrunf` -> `alt 0: always = true`, complete PASS.
- `.bots guide cond 149940 Vpdkrunf` (money 2050) -> `money,100000 >= = false`; Halsey (123958) -> `= true`.
- `.bots guide cond 46504 Fanley` in Brewhall -> `wmo_area 55238 [target 'Stormstout Brewhall'; bot in wmo area 56034 'Stormstout Brewhall'] = true`, PASS; at Chen's door -> all three false, bot in wmo area 56042 'Stormstout Brewery'.
- `bots guide condstats` stays "none": it counts only |only/|future rows read by the live evaluator, not trace rows or complete rows.
