# Sentinel of Winter 244100 at +20: the boss beside the Fractured Shivercore

`docs/evidence/i1903qk/` belongs to another set; this one is `i1903qk-sentinel`.

Three server runs:

- **Wave 1** (code c1fdec131b80): staged without `cleared 3207`; every party stopped at The Hoardmonger's gate, no fight with the Sentinel.
- **Wave 2** (code f4481db91c1, the change merged with slice/i1903qo 2e9db13111f and slice/i1903qf 67094b1dcf3; run 2 of its archive): `set.stage`, then `topup-1.stage` and
  `topup-2.stage` while it ran.
- **Confirmation** (the same binary with `guide.patch`'s place of the tank, run 3): `confirm.stage`, three parties.

## Wave 2 was staged in three parts

`set.stage` sent four parties on route `log-24460440` with `pulls_done 32`. That route walks past the Territorial Matriarch 12195031 and her pack under Shroud of Concealment
in its passage 3, before pull 19: with the later pulls done the passage is not played, the pack stands, and the party walks to and fro before it (`tables/idle.txt`). Two of the
four reached the boss after 1142 and 1419 s; the other two stalled, and the guide then sent them past the living boss to the way out behind him (link 1194). The same happened
to one party of `log-23320902` (i16). Six parties were therefore added on the route `log-23320902`: four with the group of log 24460440, two with that of 23351536.
18 parties were staged; 15 reached the boss; 14 fights were played out; the fifteenth (i11) was cut off by the restart for the confirmation, 204 s in, with nobody dead.
A party's time is compared with the log its group is from, whatever route it walked. blood's log is a +24 key: its ratio says less.

## Against the check

See `tables/wave2/` and `tables/confirm/`.

| | i1903pr | wave 2 | confirmation |
|---|---|---|---|
| killed on the first try | 10 of 12 parties | 14 of 14 fights played out | 3 of 3 |
| without a death there | 10 | 14 | 3 |
| time over the log's, most | 1.33 | 1.22 | 1.25 (250.6 s of 200.2) |
| boss within 9.1 yd of the core as it dies | 16 of 72 | 62 of 93 | 14 of 20 |
| circles without an order / without a logged reason | 2 / 2 | 1 / 0 | 0 / 0 |
| members outside the eye as the storm starts | not counted | 1 of 200 | 0 of 50 |
| Winter's Shroud landed | 11 in 11 fights | 5 in 14 | 2 in 3 |
| Divine Shield on a root | 2 | 0 | 0 |

**Not met: the boss beside the core, 67 % of the asked 75 %** (logs 61 of 66; i1903ph 17 of 89).

`readers/beside.py` measured to where a core landed. 16 of 102 cores were moved up to 32 yd before they died, so it now measures to where the core stands as it dies;
`tables/beside-before-corrected.txt` holds the older waves by the same rule. `tables/before-*.txt` are by the old one. The logs' reader takes the core's first place.

## Where the boss is not beside the core

`tables/wave2/cores.txt` (the 14 fights played out, 87 cores killed):

- **North wall, 6 of 25 within 9.1 yd; most of the others 11.2 to 11.4.** The boss stops about 8 yd short of its tank. A core at (4566, -5179) lies on the edge of the floor: the tank
  cannot stand beyond it, so the boss does not come nearer. The guide's last place before Shattering Frostspike (4580, -5182.3) leaves the boss facing 31 to 58
  degrees off the wall; the nearer core lay 7.5 yd off in 6 of 11 casts at 40 degrees or less, in 1 of 37
  above (`face.txt`, counted before the last fights were over).
- **Open floor, 50 of 62.** In i7 the tank soaked the first core's Rimeshatter for 6 s before it went to the second (37.0 and 102.4 s into the fight); the other misses were not traced one by one.

## Tried and taken back: `guide.patch`

The tank due east of the boss (4583, -5187.5) before Shattering Frostspike. The boss faced along the wall where it stood there, but in 7 of 10 casts it had stayed away from the wall,
at (4581..4604, -5193..-5203), since the new place is within its reach from the south. 14 of 20 cores within 9.1 yd against 62 of 93, one kill at 1.25: no gain shown, so the
branch holds the guide as it is on `bots` and the C++ that wave 2 played.

## Circles without a soaker

Wave 2: 93 circles, 1 without an order: i12, 8.6 s into the storm, 27.3 yd from the boss, 13.3 yd outside, reason `far`. `soak_unasked` told `waits` twice more, both circles
were soaked. Confirmation: 20 circles, all ordered, one empty (its tank refused with `range`; then `nobody`, each member named).

## Winter's Shroud 1235829

5 landings in 14 fights, all in three parties with the group of log 24460440 (i3 three, i13 and i14 one each). It has three interrupters: the tank, the Rogue and the Mage. The
cores stood 18 to 31 yd from the Rogue and mostly as far from the others: the Rogue's order was refused (`touch_at_step_in`, `beyond_step_in_yards` 28.7), the tank's with `tank_no_step_in`, or the Mage's
Counterspell had just gone to the other core. In i14 the Mage stood 8 yd away and had no order; why was not traced. Cause: the two cores stand about 30 yd apart and the party is at one of them. The confirmation's two landings, both in i11 14 to 31 yd from everybody, had no order that could reach the core in time.

## Eye and roots

40 storms: 1 of 200 members outside as the storm started, the Mage of i14, 20.4 yd out with its order accepted; it took two ticks (78 % of its health). No Divine Shield on a root.
