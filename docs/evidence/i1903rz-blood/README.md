# Route blood with the gather, stand and dispel changes

Den of Nalorakk, 14 parties in one wave on `207dc4767e6` (branch `slice/i1903rz`, base cba013179e29): route blood five keys at +20 and four at +21,
route log-23320902 five keys at +20. The keys started at the entrance and were played to 1500 s. `set.stage` is the stage file.
Baselines: i1903qt (blood +20, 8 keys) and i1903rh (blood +21, 8 keys, build a7463774675). i1903qt's build is on another line of commits, so i1903rh is
the closer control for the code; it is at +21.

## Results

| check | limit | this wave | |
|---|---|---|---|
| blood +20 deaths to Sentinel of Winter's death | 0 in 5 of 5 | 0 in 4 of 5, za 3 | fail |
| blood +20 seconds to Sentinel's pull, each | 1065.0 | 977, 993, 1020, 1037, 1067 | fail by 2 s |
| the same, median | 1038 | 1020 | pass |
| blood +20 party damage a fight second to the pull, median | 1.676 M | 1.671 M | fail by 0.3 % |
| blood +21 deaths a key | 2.12 | 1.00 | pass |
| blood +21 seconds to the pull, median (mean) | 1111.5 (1190) | 1158 (1149) | fail on the median |
| 23320902: a foreign pack joins at the tank's draw or leap | 0 of 5 | 0 of 5 | pass |
| healer dies with Cryo Surge after a dispel of another member | none | none | pass |

Files: `tables/window.txt`, `window-23320902.txt`, `places.txt`, `joined.txt`, `cryo.txt`, `yields.txt`, `deaths-ready.txt`.
No leap of a tank was refused for creatures it does not pull, so the draw without a join on 23320902 does not show that rule at work.
Avatar of Determination 12195065 still joined in two of the five keys at other moments: zk 269.6 s on the Rogue at the stand, zl 625.0 s on the
tank between pulls.

## Each change on blood

- **Healer and ranged members stand outside the strike that follows a prison: harm.** At the landing of Glacial Tombs 40 of 150 healer and
  Elemental samples stood 12 to 20 yd from the Avatar of Determination (i1903rh 4 of 160, i1903qt 7 of 130). Those were held 6 s and more in 42 %
  of cases, the ones within 12 yd in 6 %. All together: 19 % against 6 % and 8 % (`tomb-hold.txt`). The strike it avoids, Pulverize 1240280, hit members
  other than the tank 0.12 to 0.25 times a key in the baselines (`pulverize.txt`). On 23320902 it killed the Mage of zm at 525.9 s, held in its tomb at its ordered place.
- **A walking pack keeps its turn: no measurable effect.** The gather at 12195071/72/78/85/87 took the same packs in the same order; four of nine keys began at 12195072,
  two of sixteen in the baselines began and drew there (`legs-1250.txt`). zf took 54 s to its first draw there.
- **Area damage waits for the pack that runs at the tank: hardly acts.** 20.2 rows a key against 20.0 and 15.4 (`waits.txt`).
- **The Guardian strikes unheld creatures first: not used,** the tank is a Death Knight.
- **The puller's charge minds creatures it does not pull: not used,** the Death Knight's leg has no charge.
- **The dispel order by health left until the next cure:** ended an order seven times; no death followed within 15 s (`yields.txt`).

## Limits

Five and four keys against eight. 10-second damage of the first minute differs between keys by more than the 3 % asked for. Raging Squall 1235641 hit the parties 10 and 7
times in za and zd, at most 1 in i1903qt's keys; the cause is not established.

## Dispels in the logs

`tables/cryo-pairs-logs.txt`: with two carriers at once, five cases, the one with less health at the dispel was cured each time, a Rogue once before the healer
itself. `tables/cryo-healers-logs.txt`: a healer that carries it alone cures itself.
