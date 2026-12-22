# Sharing the charging Echoes at Nalorakk 246404 (Fury of the War God 1243002)

Builds: base 58ad1129a99, `corr1` 0514e015bf5, `corr2` 90a6719a5d0. The earlier group is `docs/evidence/i1903ea/den-key{24,20}.stage`; the new group (Blood, Holy, Subtlety, Arms, Elemental) is `stage/`.
"Before" is the archived corr3 wave of `docs/evidence/i1903kq` (37b69655fd9, earlier group), read with this set's reader. It is an older build than the base, 27 source, SQL and
rotation files apart: no wave of the base with the earlier group was completed.

| +24, earlier group | before (i1903kq corr3) | corr1 | corr2 | seven reference logs |
|---|---|---|---|---|
| parties | 8 | 8 | 8 (one a replacement) | 7 |
| Echoes stopped while the tank lives: tank / healer / dealers, % | 31 / 11 / 57 | 92 / 1 / 7 | 95 / 0 / 5 | tank 47 |
| an Echo that got through | 0 | 0 | 0 | 0 |
| killing blow Echoing Fury 1243408 | 9 | 1 | 1 | |
| deaths with any Echoing Fury in the last 8 s | 12 | 2 | 2 | |
| tank killed at a Forceful Slam 1297797 / Slams on it | 5 / 79 | 1 / 79 | 3 / 60 (without the replacement) | |

At +20 (four parties) the tank's share is 13 %, 93 % and 98 %, with no death to an Echo in any of the three. Tables: `tables/fury-*.txt`, `tables/slam.txt`, `tables/deaths-corr2.txt`, `tables/reference.txt`.

- corr2's party fg is left out of the row: the driver placed a member again as the pull began (reset after 0.3 s) and logged the party out 94 s into the next pull. Party gg, staged before the wave was
  read, replaces it. `fury-corr2-24.txt` still holds fg's Fury (9 entries for 8 suffixes); the 95 % is from the other seven and gg.
- corr2's two deaths are both gg's: its tank, last alive (killing blow an Echo), and its Feral, hit by two Echoes 7 s before Echoing Maul killed it.
- The tank takes about twice the share the reference tanks take.
- New group: base 82 % of 113 Echoes by the tank, but no Fury there had four members who had not died before it, so that share says nothing of a plan. corr2, two parties: 83 % of 23.
- `encounter_death` also lists the absorbs of Shroud of Purgatory, so "killing blow" is not valid for the Blood Death Knight.
- A scream of Zul'jarra comes from an Echo that got through or from a Forceful Slam nobody soaked; the reader tells them apart by the script's log line.

Not measured alone: the corrections of corr1 and corr2 went in together. The tidy gate was stopped before its result.
