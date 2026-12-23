# Healing Breeze, the Spirit at the Salmon Pool, Warding Incense, the waits (item 1903)

Code only: no party ran on this build. "Before" is the eight recorded keys (`RAW-WINDOWS.md`). Proof here: the build, the boot, the unit
cases of the three rule headers (640 assertions, `readers/three-test-files.sh`). No in-game effect is shown yet; the seconds are estimates.

## 1. Healing Breeze 1297696

- `tables/breeze.txt` (`readers/breeze.py`): 148 begun, 105 interrupted, 22 stopped, 21 healed. 29 stored logs: 355 begun, 38 finished;
  amount, cast time and cadence match ours.
- `tables/spent.txt` (`readers/spent.py`): of the interrupts away during a Breeze none stopped, 69 had gone to an Earth Bolt while the
  Breeze's timer was known, 14 to an Earth Bolt before the caster fought, 19 to another Breeze; median 6.1 s before the Breeze.
- The planner saw 6 s ahead, an interrupt is away for 12-15 s; a heal cost only the health missing as its cast began.
- Open: Tenders 28-57 yd from everybody, with no escort ordered (key ab, 135-167 s).

## 2. Spirit 11000593 at Salmon Pool 11000498

- 3.9 yd apart, and the Spirit has the crowd control immunity set -172: no far side, no hold. `BotWayOrders::LeadsPuller` cannot help.
- The +24 reference shows no use of either pool and kills one Spirit, that of its seventh pull. Five more logs (keys 14-33) show no
  cast of the pools' spells 1239040 and 1239227 either, only Gather Berries and Gather Apples.
- Blood keys: Berry Bush 11000478 was refused at 7.6 s because the detour was measured from the tank's place at the start (118 yd) instead of
  the gather's place (37 yd, bound 40). The walk to 11000498 then woke the Spirit, and the errand to pool 11000458 was called back
  (ab 363.4 s), as was one to an urn 16 yd off (cb 416.2 s).

## 3. Warding Incense

- The recorded keys do not hold the failing case. The code closes the use when the stand forms and does not read the timeline.
- The aura is 5 % versatility on the party for the time of the key's first gathers; a use costs one dealer 4 s and the walk.

## 4. Three waits

- aa and ab: walk 45 s + passage 60 s + pull 45 s for a member that took use link 976 ahead of the tank, then link 975 back to the start.
  The base commit already stops the first hop. New here: one bound for all three waits.
