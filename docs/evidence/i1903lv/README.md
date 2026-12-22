# i1903lv: the Guardian Druid of 1gtpwxF3DGCTaXhP#10

A timed +24 without deaths, item level 337, Elune's Chosen. Base: b13560609cd's rotation rows are judged below; the base window ran on
5723aa6ad2f. The staged Guardian has the logged gear, talents and runes. One wave a build: two bots on one dummy, two on eight, 60 s; then
the four against six Thornclaw Gatherers (241813) each, 60 s.

- `effects-druid-guardian.txt` (from `loadout.txt`): every effect with verdict and source. "has a script" was there before and not measured.
- `hits-like-conditions.txt`: damage a hit outside Incarnation, not critical, base and final. The log's group has Bloodlust, Battle Shout and
  other buffs the dummies' bots have not; these stay in the ratio.
- `window-base.txt`, `window-final.txt`: all hits, casts a minute, Ironfur uptime, damage taken and absorbed. The ratio there compares means
  over different numbers of critical hits and Incarnations. Healing ratios there include overhealing on our side only.
- `log-combat-starts.txt`: when the logged Guardian used what in seven combat starts.
- `key20.stage`, `key24.stage`: the i1903kt group with the Guardian in the Blood Death Knight's place; `.bots stage check` passes, not run.
- `slice.check`, `guard.stage`, `readers/`; raw files in `RAW-WINDOWS.md`.

## Casts a minute

| | log, whole run | one dummy base / final | eight dummies base / final | six creatures base / final |
|---|---|---|---|---|
| Ironfur | 23.5 | 13.7 / 11.0 | 19.2 / 18.3 | 14.3 / 17.7 |
| Ironfur uptime | 89 % | 92 / 77 % | 87 / 80 % | 86 / 86 % |
| Thrash | 15.7 | 15.5 / 11.4 | 16.5 / 14.2 | 12.5 / 14.8 |
| Moonfire | 14.2 | 17.8 / 17.9 | 0 / 15.6 | 0 / 13.8 |
| Mangle | 10.0 | 11.4 / 9.6 | 0.5 / 6.4 | 0 / 7.4 |
| Swipe | 0 | 0 / 0 | 28.8 / 0 | 32.6 / 0 |
| Frenzied Regeneration | 5.2 | 0 / 6.9 | 0 / 7.8 | 0 / 9.5 |

Ironfur uptime is counted from casts at 9 s each for the bots and from buff events in the log. On dummies, which hardly hit, it fell: the
Rage goes to Frenzied Regeneration and Maul.

## Open

Moonfire's tick is 0.68 of the log where its hit is 0.86. The server's hit and tick stand in the ratio of the coefficients 0.212 and 0.184,
which are in the client data and in SimulationCraft's spell data alike; neither names a modifier of the tick alone. Not fitted.
