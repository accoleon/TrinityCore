# The Hoardmonger at +24: the 22 deaths, and the plans replayed on the recorded casts

Offline only: no party ran on this build. Pulls ba5 bb6 bc7 bd8 bd9 bd14; the numbers are those of `tables/dossier.txt`.

| rank | primary cause | deaths | which | reached by |
|---|---|---|---|---|
| 1 | a Hearty Bellow with no own defensive and no external on the member, the healer alive | 10 | 1 2 3 7 8 14 15 16 20 21 | own plan and external plan: all; 14 only if Divine Shield is ready |
| 2 | the healer dead, the rest follow | 8 | 10 11 12 13 17 18 19 22 | 11 12 17 18 22 have a cover; 10 13 19 only by keeping the healer alive |
| 3 | throws (Spoiled Supplies, Toxic Spores, Bonespiked), nothing ready | 4 | 4 5 6 9 | not reached |

Beside those: the healer walked back to the boss through the ticks in 8 14 20 and partly 7; the member stood below 80 % at the strike in 1 2 11 15.

- `tables/replay.txt`: `readers/replay.cpp` runs `PlanFight` and `PlanRaidTurns` at the recorded bellow times, with the raid cooldowns as they
  were cast. A cover is planned on 15 of the 15 bellow deaths with Divine Shield ready, 14 without. The recordings do not say whether it was.
  It assumes a cast succeeds when planned, cooldowns as last cast before the pull, and an even 40 % for Feint.
- `tables/margin.txt`: the bellow's damage times 20/30/40 % against the killing hit's overkill. It says the killing hit is outlived, not the
  ticks after it. Death 2 is not outlived with Divine Protection's 20 % alone. Its rows 13/14 and 20/21 are one tank death each (Purgatory first).
- `tables/projection.txt`: the loss forecast before a strike.
- Before the pull's first bellow, which every member outlived, the healer had spent Blessing of Protection in 4 of 6 pulls (ba5 bc7 bd8 bd14)
  and Blessing of Sacrifice in 3 (ba5 bb6 bd14).
- Anti-Magic Zone does nothing for a bellow: it is physical (spells 1234681, 1235125). It belongs on the throws.
- Arms and Spoiled Supplies: 0.97 hits and 0.50M a set here, 0.83 hits and 0.48M a set over eight logs. The factor 2.75 came from one log.
