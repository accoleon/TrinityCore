# i1903hl: the offerings during the first gather, and the reference's first pack with all five members (Den of Nalorakk, +24)

Base slice/i1903hd (c22f92d4479) with slice/i1903he (631843c9cc0) and slice/i1903hc (e0c2e4f2f53) merged in, no conflicts. Reference 26582959.
Six parties an arm: counts and medians, no rate.

## 1. The offerings

**In the 24 stored logs** (`offerings.txt`, `berry-cost.txt`):

| use | when | who | is the party in a fight |
|---|---|---|---|
| Berry Bush 244941, 22 of 24 logs (+16 and +5 have no berry cast) | 20-28 s, within about 6 s of the tank's first damage; +24: 21.9 s | 20 times a dealer or the healer, twice the tank | yes, the tank is drawing the first gather; in 19 logs the user has dealt no damage yet |
| Barrels of Apples, 99 casts | median of a log's first: 109 s; +24: 220-244 s | whoever is near | mostly at the end of a pull: 82 of 99 within 12 s of the user's own damage |
| Placing Offering, 149 casts | +24: 243-255 s | +24: the healer five, the Feral one | 95 with no fight, 54 in one; at +24 while the tank holds the 7-8 creatures drawn to The Hoardmonger |

- The Salmon Pool leaves no cast in these logs (one Fishing cast, +4), so its time is unknown.
- No log uses Berry Bush 245750, the one ours walked to.
- At +24 the user first deals damage 7 s after the median of the other dealers. Over the 22 logs it is 4 s before them at the median (13 not later, 9 later, up to 29 s).

**Why ours sent a dealer** (`BotGateOrders`):

1. At the key's start the first pull is over 200 yd away, so the puller walks for the gate and the uses were shared out as if nothing were left before the boss, with
   no bound on the way. On the cleared map the 250 yd to 245750 wake nothing. On the ordinary map creatures stand on that way, so no control party did it.
2. **The gather was not counted as a fight.** The order was given at 0.4-0.5 s, the gather decided at 17.5 s.
3. It did not come back because an errand ended only for the member's own fight, death or time limit (86 s here). Nobody asked whether the party fought. It used the bush at 72 s.

**The fix**

- With route pulls left before the gate's boss, the gate does not lead: an errand is at most 40 yd longer than the party's own way (120 yd for a guarded spawn, not during a draw).
- A member under way turns back once a drawn gather makes its detour longer than 40 yd, or in the fight unless it is within 8 yd of the spawn. Row `Group.gate.turned_back`.
- Unchanged: uses while the puller holds the pack carried into the boss, as the logs show.
- Found by the first two waves: an errand is not given across a link (the member stood at the entrance), and the spawn the puller had walked to stayed reserved, so nobody took it.

**Ordinary map, final build** (run 6, bound 11, `errand-cost.txt`, `errands.txt`): the bush was used in 6 of 6 parties at 21.3-29.9 s (reference 21.9 s), 24-26 yd of detour. Nobody
went to 245750. The user's first damage came 0-3 s after the last other dealer's, in kd 9 s; it dealt damage in as many of the 30 s after the stand as the others, within 3 s.

**Not measured: the other five offerings.** The window ends with the first gather. Earlier runs needed 5-8 min from the last route pull to the sixth use, against 36 s in the reference.

## 2. The stacked pack (run 7, `stacked.txt`)

Setup as i1903gz's wave 2: `clear-map.sql`, `stack-first.sql`, `PullMaxNearby = 20`. Differences:
- `GatherMaxCreatures = 0` instead of the per-run command; the tank's decision was 17 (`forced`) in all six.
- The slice guard refuses writes to the characters database, so `route.sql`, the stand row of chain 12 and the clearing of the learned rows were left out. The first gather is the same 17 creatures; its guide stand (4303, -5033) is where they are stacked.

**Four of six parties lived through it without a death.** ra, rb, re and rf had all 17 dead at 74-76 s. rc and rd wiped at 67 and 64 s. In i1903gz all six wiped.
All five members fought in every party.

**Left over:** in all six the Outlaw was still sent to the bush at 16-18 s, 0.3-0.6 s after the tank had decided the pull, and turned back 1.5-2.1 s later, before the first damage. A pull that is one
stack is not a drawn gather (`nothing_to_gather`), and until the tank is in combat it counts as no fight, so the guarded bush's 120 yd bound applied. It cost a few seconds of walking; not changed.

| | reference | median | parties ra rb rc rd re rf |
|---|---|---|---|
| damage, first 60 s, M | 303 | 334 | 342 361 305 321 330 338 |
| damage, 45 s from all 17 in the fight, M | 289 | 272 | 280 284 **249 257** 278 266 |
| healing, first 60 s, M | 42.8 | 48.5 | 47.8 48.3 46.2 52.9 48.7 49.6 |
| first Spirit of Hunger dies, s | 41 (joined at 9) | - | 70 49 **never never** 52 56 |
| casts of Feast of Misery, first 75 s | 1 | - | 3 2 **3 3** 2 2 |
| lowest member but the tank, 60-75 s, % | 35 | - | 5 55 **0 0** 27 19 |

**The comparison favours neither side cleanly**: our 17 creatures all fight from the first second, the reference's join over 15 s and more follow, so the 45 s row is the fair one for damage.
A tank at 1 health (ra 62.6 s, rb 68.3 s) is no bot error: a Stagger tick does not kill, and the reference's tank has the same at 37.2 s (overkill 19197, 1 health left).

### The two wipes

| | rc | rd |
|---|---|---|
| first death | Restoration 64.5 s (Outlaw the same second) | Restoration 63.0 s (Outlaw the same second) |
| its last 6 s | Razor Dive x6 1438k, Feast of Misery x3 654k, Rotten Supplies 237k | Razor Dive x7 1584k, Feast of Misery x3 766k, Rotten Supplies 240k |
| the reference's healer, same 6 s | Razor Dive x5 936k, Rotten Supplies 185k; lowest 59% | Razor Dive x7 1325k, Rotten Supplies 185k; lowest 40% |
| its defensives | none ready: Astral Shift 59 s, Spirit Link 53 s, Healing Tide 64 s ago, potion 2.5 s ago | none ready: Astral Shift 54 s, Spirit Link 52 s, Healing Tide 62 s ago, potion at 40 s |
| the reference then | no defensive: two kicks, Purifying Brew, Healing Stream Totem | the same |

### Causes, ranked (inferred from six parties; each needs its own test)

1. **The Spirit of Hunger lives past 60 s and casts Feast of Misery a third time**, on top of a Razor Dive on the healer. The three parties with a third cast fell to 0, 0 and 5%; the
   three without it stayed at 19% or more. The two that wiped also did the least damage (Outlaw 43 and 49M in 45 s, others 55-59, reference 64). Feast took 6.1M from the four others in 60 s, 2.2M in the reference.
2. **Healing Tide, Spirit Link and Astral Shift are spent in the first 12 s**, while the lowest member but the tank is at 72-76% (median): Healing Tide at 0-1 s (reference 39 s), Spirit Link at 10-12 s, Astral Shift at 6-9 s. Rallying Cry comes at 28-33 s
   (reference 41 s). Nothing is left at 60 s.
3. **The healer's second Liquid Luster at 2-4 s, the reference's at 34 s.** It is over at 34 s; the reference's still runs at 61 s, where one Razor Dive tick takes 187k against our 230-243k.
4. No cause seen in the tank's cooldowns: Fortifying Brew at 28-44 s (rd 10 and 63 s; reference 39 s), and more Leg Sweep and Paralysis than the reference.

## What the next party run must show

| read | good | bad |
|---|---|---|
| `Group.gate.errand` before the first stand | 244941, detour under 40 yd, used by about 30 s | 245750, or a `yd` over 100 |
| `Group.gate.turned_back` | rare, within 3 s of its errand | many, or long after the errand: errands given too late |
| first use to `gate.done` | six uses soon after the last route pull | minutes, as before: the open part of this item |
| first Spirit of Hunger | dead by 50 s, at most two Feasts | a third Feast |

## Merge note

- `BotGateRules`: `GateLeads`, `TurnsBack` new; `DetourBound` has other parameters (drawing, guarded, routeYd, guardYd).
- `BotGateOrders`: `PullsLeft`, `ErrandOnWay` new; `ShareErrands` (rally point before the errand checks, turning back, link check, the puller's spawn released), `Decide` (the puller walks beside an errand).
- `BotCrossOrders::NeedsLink` new. `tests/game/BotGateRules.cpp`; `tests/game/BotFloorRules.cpp` names `Catch::Approx`, without which the offline tests of i1903hd do not compile.
- No SQL and no new `Bot.*` key. The slice's configuration has the five keys of the merge round that live lacks.

Readers: `offerings.py`, `berry_cost.py`, `gate.py` (all rows; `errands.txt` is its cut), `errand_cost.py`, `stack.py`, `names.py`; `roster.sh` stages and deletes the parties. `offerings.py`, `berry_cost.py` and
`stack.py` need `/tmp/gs/lib.py` and `/tmp/gz-ref.json` (i1903gz's `ref_events.py`).
