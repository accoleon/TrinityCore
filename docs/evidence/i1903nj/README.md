# Den of Nalorakk: the time the +20 keys lose outside the bosses

Read from the eight recorded keys of `docs/evidence/i1903nb` (events: `RAW-WINDOWS.md`). No key was run on this code: every number below is
from the keys before it, and the seconds a correction gives are estimates. The code was built and booted once; its pure rules' cases
(BotPatrolRules 190 checks, BotCrossRules 131, BotDungeonPrepRules 208) pass in a small program over the headers with a stand-in for the test macros, not in the
test binary. The parts between the rules and the world (the order lanes) are compiled and not exercised.

## 1. The run back's patrol hold

`BotPatrolOrders::RunBackAnswer` asked each tick whether a patrol meets the next 60 yd of the way, and forgot its last answer. Patrol 11000504
stood at the edge of that look (54 to 42 yd away), so the answer changed from tick to tick; each `goes` started the walk and the next
`holds` stopped it. Key ac: 296.5-309.6 s, every member 11 to 13 s for 38 to 40 yd (5.5 s at run speed), 6 to 7 s lost (`tables/run-back.txt`). In ba the wait
clock also ran on through the walks between two holds until its 60 s were spent.
Now a walking member stops only for a patrol on the next 35 yd, a standing one walks on when all 60 yd are clear, and a clear way ends the wait clock.

## 2. The healer 624 yd back (key ab), and three members in key aa

`BotCrossOrders::StallProbe` asks for a link toward the guide's next step for any member that stands. After Sentinel of Winter a member stood in the
mouth of link 976 (Ethereal Pyre 616428) and took it ahead of the tank: ab the healer at 1461.9 s, aa Subtlety, Arms and the healer at 1517.4 s.
The guard only refused while the tank was within the mouth's radius + 3 yd; it stood 11 to 21 yd away. At the far side `follow` looked for the way back to
the tank and took link 975, which leads one way to the dungeon's start. The tank crossed 5 s (ab) later and waited at the far mouth: 45 s
(walk hold), 60 s (`BotPassageOrders::HoldsPuller`), 45 s (pull hold) = 151 s in ab, 158 s in aa, for a walk through the whole dungeon. The three waits are
not changed: nothing shortens that walk.
Now a member leaves a use link to its tank while its own walk reaches the tank, and waits at a far mouth the tank is on its way to
(`BotCrossRules::WaitsForTank`; row `Travel.navlink.cross` result `waits_for_tank`). A run back is not held.

## 3. Creatures of neighbouring pulls

| case | who woke them | rule |
|---|---|---|
| ac 228 s, Spirit of Hunger 11000565 | worn proc 1310209 of Arms at the Earthwhisper Tender that trailed the tank past the patrol | the fetch below |
| ac 231 s, 11000593 | the tank itself, 13 yd off, on its way back with pull 9 | the fetch below |
| bb 326 s, 11000593 | the tank itself, 13 yd off, on the same fetch | the fetch below |
| bb 333 s, 11000565 | the healer's damage 81297 beside the Tender, on its way to the tank | the fetch below |
| aa 204 s, 11000565 | the patrol met the tank on its way out to pull 8 (17 yd); Arms died | the way's patrol check below |
| ab 107 s, pull 7 joining pull 6 | the overlap rule: a pull taken on purpose, as the reference takes 6 and 7 (125 and 132 s) | none; the gather's plan had refused the pair at 88 s (chance of a death 68 % over 32 %) and the overlap accepted it at 107 s |
| the five +20 keys, 343-473 s, 11000593 | the tank on its walk to the gate's object 11000498, 4 yd from the Spirit | open, below |
| ba 410 s, 11000593 | the party on its walk to pull 9 past the Spirit (tank 17 yd, healer 16 yd); the first hit is not in the events | open |
| bc 360 s, 11000593 | Elemental's Chain Lightning overload 45297 in the fight with pull 9 beside it | open: area damage is not held for a creature off the route here |

ac and bb: pull 9 was 108 and 110 yd off in a straight line and inside `Bot.Dungeon.OverlapPullYards` (120), but the tank's way round the Keen-Eyed Strikers was
229 and 197 yd. It was gone 41 and 38 s from a fight it had opened a second before. `BotPrepOrders::NextBeside` now measures the way the puller walks
(`way_far`) and asks whether a patrol meets that way out and back (`way_patrol`). Of the 67 recorded fetches three had a planned way over 120 yd: these two and cb 819 s
(146 yd). `docs/evidence/i1903nc` covers the tank's chase and gate walks and the worn proc while a leftover fights; it does not cover the choice of a fetch.
The Spirit by the gate's object is woken in each +20 key because the object lies in its aggro radius; it lives 43 to 52 s there, alone.
Whether the new patrol check would have refused aa's fetch at 195 s (way 116 yd) is not known: the patrol's course is not in the events.

## 4. Where the seconds go

`tables/lanes.txt` (these keys), `tables/lanes-mj.txt` (the set before). All three stretches together, the reference 1069 s = 960 fight, 12 walk, 98 wait:

| | aa | ab | ac | ca | cb |
|---|---|---|---|---|---|
| fight and draw | 1207 | 1199 | 1277 | 1288 | 1176 |
| walk | 186 | 179 | 194 | 206 | 193 |
| recovery | 95 | 69 | 66 | 0 | 0 |
| wait | 239 | 217 | 114 | 166 | 157 |
| sum | 1727 | 1664 | 1651 | 1660 | 1526 |

"Wait" goes to the lane of the tank's last row within 8 s, a reading and not a measurement; "no row" in aa and ab (91 and 92 s) holds the silent 60 s of `HoldsPuller`. No second was
assigned to drinking, which is not proof that nobody drank.
aa against the set before, +184 s: recovery +59, the wait for the members behind and its silent part +100, the gate's object +27. ca, +131 s: all of it fight
(+102) and small waits; its enemies got 123 M health back from Healing Breeze, 0.7 M in the set before (part 5).
Vampiric Speed stood on these parties 50 to 100 % of the time and does not after its correction: walks get longer than in this table.

A larger `Bot.Dungeon.OverlapPullYards` (`tables/bound.txt`). "Most" is the time from the refusal to the end of that fight; the fight's own health still has to be
killed, so what is hidden is about the walk to the pull:

| bound | most, mean of five | walk hidden: aa ab ac ca cb | mean |
|---|---|---|---|
| 150 | 176 s | 38 38 18 93 93 | 56 s |
| 175 | 229 s | 88 84 86 93 93 | 89 s |

Neither counts the projection's own refusals after the distance, deaths, or the way length now measured against the same key. The tank is away 40 to 50 s for such a pull.

## 5. Spirits of Hunger

Not the target choice or the reach: the share of the party's damage on them is the same (0.20 beside five or more creatures, both sets) and the second member hits them within 4 s in nearly
all lives. Two things changed (`tables/spirit-rows.txt`, `tables/enemyheal.txt`):
- the two Spirits of ac and one or two of bb were left by a wipe and fought again; their lives count 165 to 269 s in which nobody hit them.
- Spirit 11000625 of pull 7 got health back from Healing Breeze 1297696 (5 % of maximum every 2 s to all within 40 yd): 13.9 M in ab, 15.5 M in cb, 8.2 M in ba, 6.3 M in ca.
  Over the whole key the enemies got back 64 M (ab), 50 M (ac), 123 M (ca) and 144 M (cb); at the 2.3 M a second these fights take, 20 to 60 s. In ca at 237 and 241 s three
  Earthwhisper Tenders cast and every kick was on cooldown (`controller.kick_unassigned`).
Open: the gather's and the overlap's projection does not count the healing of casters beyond the party's kicks. That is code in `BotGatherCapacity`; it is not in this set.
