# Volatile Totems shared out among the dealers

One wave of 8 parties at +20 on dc10dd7aff7 (six begin before Loa Speaker Nanea, two before the Ruthless Totemcallers, one of those reaches her too). The
logs are the seven +20 logs of i1903qe-totems. The commit after the wave (the rune's second branch) is built and booted, not played.

| | log | i1903qe | this wave | wave / log | asked |
|---|---|---|---|---|---|
| fights with Nanea won | 7 of 7 | 4 of 12 | 7 of 7 | | no wipe |
| deaths by Volatile Flames | | 73 | 0 | | none in 5 of 6 |
| Volatile Totem: life, median s | 5.33 | 6.21 | 6.65 | 1.25 | 0.75-1.33 |
| Volatile Flames: strikes a totem | 8.62 | 20.8 | 11.2 | 1.30 | 0.75-1.33 |
| fight, median s | 82.2 | 88.5 | 76.9 | 0.94 | to 1.25 |
| Magma Totem: life, median s | 2.13 | 0.99 | 1.33 | 0.62 | 0.6-1.4 |
| Searing Magma: strikes a totem | 8.97 | 4.70 | 5.65 | 0.63 | 0.6-1.4 |

Volatile strikes, Magma life and Magma strikes lie just inside their bounds; 54 and 48 totems.
Single fights against the log of the same route: 24460440 107 s and 136 s (log 98), 27677950 104 s (log 77) are the long ones: two of the seven are over 1.25.
The i1903qe column counts its whole archive, later attempts too; its README counts the first 260 s of a key.

## In the logs (`who-strikes-logs.txt`, `presses-logs.txt`)
- The party splits. Two members have over a tenth of a totem's damage in 24 of 48, one in 11, three in 11. The first of three falls after 1.7 s, the second
  3.9 s, the last 6.7 s, counted from the first strike on any. Melee members walk 20 to 40 yd to the later ones; the tank strikes them as well.
- The members have a median of 73 % health at a strike, 44 % in the lowest tenth. A strike takes 29 % of maximum health before reductions.
- Pressed more in the 9 s after a summon: Roll, Grappling Hook, Sprint, Holy Light, Chain Heal, Healing Stream Totem.

## Causes
- All dealers went to one totem, the first summoned. That is the 25 to 50 % at 0 to 8 yd: with three dealers alive 24 % of the samples have an order on that
  totem and each of the 38 others has them on another one (`near-tank-i1903qe.txt`).
- One more than 8 yd from the tank ranked after Nanea, and the orders turned round each time the tank stepped over that line (`trace-i1903qe.txt`, 175.0 to 176.5 s).
- Now `BotTargetPlan::ShareBurners` weighs what each such creature takes from the party while it lives against the damage lost on the way. Its harm is its row in
  `bot_gather_incoming`; no id is in the framework.

## Open
- The last of three totems falls after 9.4 s (log 6.7). In 4 of 18 summons two dealers went to one totem and none to another (`first-orders-wave.txt`); at 137 s of
  instance 3 the one left was 16 to 20 yd from both ranged dealers, which were sent 45 yd. Why it was no candidate is not in the archive. Three
  summons show no order in that reader's window of 2 s.
- The tank and the healer get no order on a totem; in the logs they strike them.
- Magma Totems: Nimble Flurry (573 strikes on others while one stands) and Divine Guidance (25) strike none now. The rune struck totems 11 times, by its second branch (repaired after the wave). Chain Lightning has 14 % of
  the damage on them; the logs have none, but only 9 of its strikes fell beside a totem, too few to call it immune. Unchanged.
- One death to Earthquake 1247367 in Nanea's fights.
- Three bots of party nh stood without their Well Fed aura (`verify.txt` of the wave).

`factors.py` of i1903qe-totems reads samples by creature alone; instances use the same guids again. The copy here reads them by instance.
`readers/` read the pickles of i1903qe-totems/readers/dump.py under `/tmp/qe` and unpacked archives.
