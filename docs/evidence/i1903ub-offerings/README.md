# Den of Nalorakk: the six offerings on route `log-22980036`

Fourteen parties at once from the entrance to second 450 of their keys: nine of `log-22980036` (ua-ui) and three of `blood` (va-vc) at +21, two of `log-23351536` (wa, wb) at +20.
The wave ran on 4e1c556b0b5. "Before" is the set `i1903tl-route22980036` (seven keys each of the first two routes, on efecb5d1db1) and, for `log-23351536`, the twelve keys of
`i1903th-route23351536`. The commits between those sets and this one are part of every difference below.

**Result: pass.**

| check | result |
|---|---|
| The Hoardmonger begun, new route: median 260 s or earlier, none after 300 | 238 s (231-280); before 311 (289-389); the log 238 |
| no creature fought that is on no pull, 8 of 9 | 9 of 9 (`tables/offroute.txt`); before 0 of 7 |
| `blood` no later than 251 s | 233 s (223, 233, 240) |
| `log-23351536` no later than 353 s | 308 s (287, 328) |
| no wipe, 13 of 14 without a death | no wipe, 14 of 14 (`tables/deaths.txt`) |

Seconds, medians (`tables/summary.txt`, `summary-before.txt`):

| route | second gather cleared | first blow on the next pull | sixth offering | last one placed | boss |
|---|---|---|---|---|---|
| `log-22980036` | 179 | 200 | 212 | 214 | 238 |
| the same, before | 183 | 217 | 284 | 293 | 311 |
| log 22980036 | 185 | 199 | see below | 226 | 238 |
| `blood` | 172 | 193 | 183 | 207 | 233 |
| the same, before | 180 | 192 | 191 | 205 | 251 |

The sixth offering column counts the click, not the end of its cast.

## The log (`tables/log-22980036-casts.txt`, `log-22980036-ways.txt`, `log-offerings.txt`)

The earlier reading took positions only from events near a spawn. The logs also hold the cast "Gather Apples" 1239300, which dates every barrel. A salmon pool leaves no cast.

| second | member | what | read from |
|---|---|---|---|
| 12-15 | Rogue | berry bush 11000478 | cast |
| 185-188 | Paladin | first of the barrels 11000492 and 11000469, after the gather's last kill (184 s) | cast begun |
| 189-192 | Paladin | the other of the two, then to the stones by 207 s | cast begun |
| 185-225 | Warrior | Heroic Leap north-east, seen at (4156, -5092), then no event for 39 s: salmon pool 11000458 | inferred: way and silence |
| 186-219 | Shaman | Ghost Wolf, no event for 33 s, next seen 23 yd from salmon pool 11000498 | inferred: way and silence |
| 198-216 | Death Knight | alone on pulls 14 and 15 | casts |
| 200 | Rogue | Sap on Earthwhisper Tender 11000592 | cast |
| 206-209 | Rogue | barrel 11000453, while the tank holds the other creatures | cast |
| 209-226 | Paladin | places all six; 5 s pass between the fifth and the sixth | casts |

So the six are 11000478, 11000492, 11000469, 11000458, 11000453, 11000498. Barrel 11000479 is not among them.

Second witness for the pool beside the Spirit of Hunger 11000593: in log 23351536 the Restoration Shaman stands at (4252, -5179) from 193 to 211 s, 10 yd south of the pool and 13 yd from
the Spirit, which nobody fights; that party's six are the same. In logs 26019547 and 26968381 a member stands at the same place (13 and 16 yd from the Spirit). In the logs that fight the
Spirit the member seen nearest before its first blow is 14 to 32 yd away, mostly on other sides (`log-spirit.txt`). The click's spells 1239040 and 1239227 have 10 yd range.

## Causes and changes

1. **The pool beside the Spirit was a fight.** Every member clicked from 2 yd, so no way to 11000498 was clear, two offerings stayed wanted while only one stood at the carried pack, and the
   puller went to fight for one of them. `BotGateOrders::StandOff` (`BotGateRules::StandsApart`) now gives a place within the reach of the click's spell, outside the reach of the creatures,
   on the ground and in sight. `ShareOut` gives such a spawn only when no free one is left (`GivenAs`), and only while the gate leads the walk.
2. **The puller's own choice.** It leaves a fight for a spawn when the members' clear spawns and those the carried pack stands at are enough (`LeavesFight`). With one offering wanted, the one
   beside the carried pack, the rule that was there (`GathersPack`) draws that pack at once: next pull 200 s instead of 217.
3. **A waypoint in lasting ground.** In a look with one party before the wave (`look/` of the archive, 9d848fe5f36) the tank stood 28 s before the boss: its next waypoint lay in Rotten Ground 1297701,
   which has no far side on the way there, so the walk never crossed. The waypoint is now moved to the dry place beside it and counts as passed there
   (`BotPullApproachOrders`, `BotGroundWalk::PassesBeside`). In the wave the puller waited at such ground once before the boss, 4 s in uc at 186 s; the look's
   wait was 28 s (`tables/holds.txt`; the later rows, from second 450, are in the boss fight). No row tells a moved waypoint, so the wave does not show the rule at work.

## What it did in the wave

- The pool was clicked from the place apart in 12 keys (9 of 9, `blood` 1 of 3, `log-23351536` 2 of 2). The Spirit 11000593 woke in none.
- `blood`: va and vb took salmon pool 11000458 as before; vc took 11000498 from the place apart at 182 s. By the rule a free spawn goes first, so 11000458 had no clear way at that
  moment, but no row says so.
- wb is the late one of `log-23351536`: its second gather ran on into creatures 11000594, 11000600, 11000601 of a pack that is on no pull of that route. wa fought them too. Not looked into.

World update (`tables/world-tick.txt`, one row a minute; the last seven cover the keys): median 0.06 ms, p95 8 to 16 ms, longest 76 ms. Host load 15 in the median, 30 at most.

## Open

- **The pool's cast is shorter here.** The logged Shaman stands 18 s at the pool; the spell is a channel of up to 22 s. Our instance script counts the offering at the click, so each pool is about 15 s
  cheaper than in the logs. The members' free seconds after it are not a like-for-like comparison.
- Why the Spirit does not notice a member 13 yd south of it in the logs is not known. Here it would, so our place is 15 yd from the pool and 18 from the Spirit.
- The wave ends in the boss fight. Whether the 70 s hold to the end of a key is not played.

## Files

`set.stage`; `readers/` (`track`, `offerings`, `spirit`, `ways`, `casts` read the logs with `uv run --with click`; the others an unpacked archive); `tables/`; `RAW-WINDOWS.md`.
The guide is unchanged: no patch belongs to this set.
