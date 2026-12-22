# i1903dw: Nalorakk (246404, encounter 3209) against 24 logged keystone runs

Offline round: no party was staged. Every number for "after" is an expectation for the later combined run.

## Sources

- Boss windows of 24 stored Warcraft Logs runs, +2 to +25 (`scripts/fetch.py`); +24 is `Rq8vjW6TXLaMwYPA#1`.
- Our side: the six Mythic pulls of `docs/evidence/i1903j` (its archived telemetry and logs, before the change).
- Archives and md5: `RAW-WINDOWS.md`.

## Ability comparison

| | logged runs | ours before | now (Mythic, Mythic Keystone) |
|---|---|---|---|
| steps from the first Echoing Maul, 65 s cycle | Maul 0, Onslaught 8, Slam 18, Maul 25, Onslaught 33, Slam 43, Fury 49 | same | same |
| Maul due while a 12-Echo Fury channels | waits for its end (130.7-132.0 for 130) | cast on time | waits |
| marks per Maul | 3, tank spared | same | same |
| Spectral Slash 1255577 reach, centre to centre | about 3.0 yd (12 applications in 24 runs) | 7.5 yd | 3.0 yd |
| Spectral Slash timing | on entry, from about 2.5 s after the Echo appears, also while it casts; none in Fury | nearest player, then 12 s pause, not while casting | on entry, as logged |
| Spectral Slash knockback | about 10 yd | none | speed 10 / 9.6 |
| Echo taking player damage | never (4 runs read) | cleaved, killed | not attackable |
| Fury of the War God 1243002 length | 10.1 s (6 Echoes), 16.3 s (12) | 3.1-4.2 s (6) | from the pace below |
| Fury pace | first Echo about 3 s after the aura, one per 1.0 s, end 0.70 s after the last | at once, 0.5 s, no tail | as logged |
| Echo charge speed | 10 yd/s or more; best fit 14-20 | 7 yd/s | 14 yd/s |
| damage relative to Echoing Maul | Fury .35, Slash .42, Onslaught 1.6, Slam about 4 | same (client data) | unchanged |

The charge speed is a fit, not a direct reading: 14 yd/s fits better than 7 in 12 of 19 Furies. The interception range of a
charging Echo (3.5 yd beyond both bodies) was not measured. An Echo appears 0.39 s before its Maul's cast ends in the
logs and at the end in ours; left as is. Normal keeps its former Fury timeline.

## Why the bots were slashed

1. The script reached 7.5 yd. Replayed on the old tracks, entries within 3.0 yd are 12 in six pulls, against 74 within 7.5.
2. An Echo killed by cleave kept slashing, while the hazard scan skips dead creatures: the "no escape at 3.4 yd" case of
   i1903m. Echoes can no longer be attacked, and a dead one does nothing.
3. Walks to a stand or mark spot went through Echoes. `HazardDetour` ran only in an encounter with a no-go disk; it now
   also runs without one, for `bot_hazard_creature_reach` creatures. In 7 of the 12
   entries within 3.0 yd the last movement in the trace is such a walk.
4. New stand spots could lie inside an Echo's reach or cast area; they are rejected.
5. The Echo's cast area counted the Echo's own combat reach (13.5 yd for a true 9.5). Share of the arena floor left
   outside every area with 6 Echoes: 4-29 % before, 23-42 % now; with 9 Echoes: 0 % before, 10-12 % now (`floorshare.txt`).
6. The walk to Zul'jarra's cover ran late: the "already behind" test was true for any creature hazard at any distance.

Logged players' distance to the nearest settled Echo (median): tank 18.8 yd, healer 19.2, damage dealers 16.8; within
3 yd for 0.1-0.2 % of samples.

## From slice/i1903m

Ported: escape rings to 33 yd, least-bad rings to 30 yd, a reach counting as a whole shape, melee chase angles clear of the
reaches (in the existing ground-turn code), its test cases. Not ported: its cover changes, replaced by point 6.

## Checked offline

- `offline-escape-tests.txt`: `tests/game/BotHazardEscape.cpp` with the Catch2 stand-in, including a nine-Echo field taken
  from a logged pull.
- Not exercised by any test: `HazardDetour`'s new call, the stand-spot rejection, the cover distance test, and the whole
  script change (it compiles and the server boots).

## What the combined run should show, per pull

| measure | before (i1903j, Mythic) | expected | fails above |
|---|---|---|---|
| Spectral Slash share of damage taken | 14-45 % | 5 % or less | 10 % |
| Spectral Slash applications per party | 2-8 | 0-1 | 2 |
| Spectral Slash damage events per player | 2.0-8.8 | 0-1.4 (logged mean 0.6) | 2.8 |
| Fury length, 6 / 12 Echoes | 3.1-4.2 s / - | 9.4-11.0 s / 15.6-16.9 s | |
| Echoing Fury hits, 6 / 12 Echoes | | 6 / 12, no Demoralizing Scream | |
| Echoing Maul hits per Maul | | 3, bearers only | |

The expectation is not a simulation: point 1 alone is a replay of old tracks, and the effect of points 3 and 4 is assumed.
The longer Fury and faster charges change the blocking the bots have to do, which no run has seen yet.

## Staging

`den-nalorakk-mythic-nine.stage` (not run, not parsed by the server): nine copies at Nalorakk, 3207 and 3208 cleared, on
**Mythic**. `cleared` does not combine with a keystone: `HandleStartChallengeMode` refuses an instance with a defeated
boss. At +24 Nalorakk is reached only by a full run (`docs/evidence/i1903cx/den-key24.stage`), or needs a stage step that
starts the keystone before the bosses are cleared. `nalorakk.check` holds the log counts for nine Mythic pulls.
