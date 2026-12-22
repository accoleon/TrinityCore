# i1903kq: Nalorakk (encounter 3209) at +24 and +20, base against corrected (item 1903)

Base bc0dd7e8267. Each wave is eight +24 and four +20 parties staged at him, each until its first kill or wipe (`readers/wave.py`). Reference: the stored +24 kill
(`i1903ey/nal/ref/24-*.json`, 223 s from the first Maul less 5 s; the +20 parties are held against the same kill). `corr1` 836d789db53, `corr2` a6b671b88fc, `corr3` 37b69655fd9.

## Table, +24 parties

| | base | corr1 | corr2 | corr3 | reference |
|---|---|---|---|---|---|
| killed of 8 (s) | 1 (437) | 2 (281, 308) | 3 (262, 263, 330) | 3 (284, 297, 367) | 223 |
| deaths, per minute | 39, 1.05 | 36, 0.90 | 30, 0.70 | 32, 0.71 | 0 |
| first death, median s (parties with one) | 131 (8) | 87 (8) | 99 (7) | 119 (8) | |
| lane at 7+ Echoes, median yd; under 4.5 yd | 5.2; 10 of 52 | 9.7; 12 of 56 | 11.3; 7 of 64 | 11.6; 7 of 60 | |
| Spectral Slash hits, per minute | 53, 1.42 | 33, 0.82 | 20, 0.47 | 18, 0.40 | |
| Echoes' own Maul that hit (+20 included) | 4 | 11 | 13 | 0 | 0 |
| taken: Maul | 0.93 | 1.00 | 0.95 | 0.93 | 78.9k/s |
| Onslaught | 0.91 | 0.89 | 0.94 | 0.90 | 147.1k/s |
| Forceful Slam | 1.02 | 1.01 | 1.02 | 0.95 | 84.4k/s |
| Echoing Fury | 0.88 | 0.77 | 0.86 | 0.94 | 52.7k/s |
| Spectral Slash | 1.69 | 0.18 | 0.21 | 0.00 | 10.9k/s |
| melee | 0.26 | 0.33 | 0.28 | 0.32 | 47.5k/s |
| damage on him to the first death, k/s | 755 | 778 | 744 | 739 | |

The ratios are medians of the parties. Casts per minute are 0.97 to 1.07 of the reference at +24 in every wave and the starts lie on it (Fury 1 s before). Outside 0.75 to 1.33: melee (this kill's value is high:
the other +22 to +25 kills take 11 to 18k/s, ours 12.5 to 15.6k/s) and, once corrected, Spectral Slash (fewer hits than the kill).

+20: killed 4, 3, 4, 4 of 4 (median 191, 178, 182, 188 s); deaths 2, 5, 0, 2.

**What this does not show.** 1 of 8 against 3 of 8 kills can be chance. The first death does not come later. The mechanics' own counts (lane, slashes, the Echoes' Maul) are the result; the kill rate is not.
Each correction was measured with those before it, not alone. Two pulls began without the whole party on the floor, and both are in the table: corr3 eg had no healer at all (it stood at the dungeon entrance as the
fight began and never arrived; the first death is the Feral, also outside), base bf had its Feral outside for 65 s. Why they were not carried along is not established; the wave script's check passed for eg.
Without eg corr3 is 3 of 7 killed.

Per ability, per death, per party, healer mana and damage per spec: `measure-*.txt`; deaths with the hits, heals and defensives of the 8 s before: `deaths-*.txt`; every slash with its cause: `slashes-*.txt`.
World updates of 150 ms or more during a pull: 0 in all four waves. While parties were staged single updates took up to 1323 ms (corr2; 251 to 317 in the others).

## Corrections

1. 836d789db53: the tank holds him where the lane is widest, drops go behind it (i1903ju's code, reviewed: a lead whose pull spot leaves the floor is no stand, a way through a reach counts).
2. dea0c0aec05: a member whose throw would end in an Echo's reach takes another covered spot. Slashes after a throw: corr1 24, corr2 2, corr3 2 (all parties).
3. 6351d3ad6e9: the tank leads him on along the lane and is there as the cast ends.
4. eace0efb277 and 37b69655fd9: the bearer of a mark. With no fully safe spot it took one inside an earlier Echo's Maul: in corr2 8 of 14 such choices, each with a spot in reach that hits nobody
   (`leastbad-corr2.txt`); corr3 0 of 8. Drops behind the lane (1.) had made this more frequent than in the base.
5. a6b671b88fc: the melee ground walk and the escape count an Echo's reach. Seen in corr1 (cd, Arms, 86 to 93 s): three seconds between the Slam's circle and an Echo's reach, then hit by the Slam.

## What remains, by deaths in corr3 at +24

- Echoing Maul 9 and Echoing Fury 9. Maul is mostly one hit on a dealer without a defensive: the Outlaw's Feint goes to Onslaught and Slam, and is over or not ready at 99 s (base bb, bd; corr1 cg; corr2 db, dd).
  The kill's Outlaw has Feint or Cloak on at 4 of its 5 Mauls. Own defensives are i1903kp's.
- Forceful Slam 7, 5 of them the tank. Of 286 Slams on it in the four waves, 16 had less than 1.7M staggered (median otherwise 2.2M); Celestial Infusion (1241059) was cast in the 12 s before in 2 of those 16 and 203
  of the other 270. This is an association, not a trial. i1903ki's.
- Overwhelming Onslaught 5, none in corr1 and corr2 at +24. Two are healers that reached the cover late at 306 s, on detours of 57 and 64 yd round the Echoes (eb, ef). One is the Feral of eg, which stood 56 yd off outside
  the floor: the start of that pull (above). Two had been slashed three and four times before.
- Damage: 739k/s to the first death, unchanged by this work (i1903kg, i1903ki, i1903kj).
- Spectral Slash at +20 in corr3: 9 hits, two deaths of the Arms (ej, el); chains from one Echo to the next.
