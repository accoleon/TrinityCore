# One threat picture for each party

A party's picture (`BotThreatPicture.h`, `BotThreatPictures.cpp`) holds every creature that fights a member, its victim, each member's threat, what the tank adds a second, stuns, taunts,
fixates and the priority targets. It is built at most every 100 ms in `BotInstanceController::Update`. Before a cast a member's expected threat is held against the core's rule for a change of
victim (110 percent in melee reach, 130 beyond).

## Two rounds of 28 parties at +21, route log-22980036

- Round one (f6c46a70724a) is no evidence: instant hits were credited to the cast before (they land inside `CastSpell`), and the stairs half was staged with Sentinel of Winter alive.
- Round two (the last code commit): `tables/compare.txt`, `tables/decisions.txt`, `tables/dealer-turns.txt`. Fourteen parties at the entrance (names in x), fourteen before the stairs (y).

`tables/threat-before.txt`: the logs at +18 and above (20 keys) beside i1903wy and i1903wh. Readers: `readers/threat.py`, `readers/compare.py`, `readers/decisions.py` (`XH_WORK` names the cache).

## Result of round two: the acceptance is not met

- First gathers: blows at others 0.72 a gather against 1.27 (i1903wy), p 0.398, not halved; the logs have 0.63. Stairs: 0.34 against 0.68, p 0.194; the logs have 0.
- Damage a second and the gather's length show no difference that is beyond chance.
- Two deaths in 28 plays (at most one was allowed). No creature had turned on either member in the 10 s before.

| key | second | member | killing blow | health over the last 6 s | stood ready | Forbearance |
|---|---|---|---|---|---|---|
| 43 | 81.6 | Menvarxm, Arms | Keen-Eyed Striker 241816, periodic 1238439 | 871k, 847k, 848k, 863k, 805k, 636k, 515k, 360k, 181k, 141k, 91k, 0 of about 1.0M | Blessing of Protection 1022 by the healer; Die by the Sword 70 s off | no row seen |
| 49 | 193.6 | Mogrunxf, Elemental | Spirit of Hunger 245855, spell 1238725 | 884k, 802k, then 586k to 0 within 10 ms, of about 0.9M | Lay on Hands 633 by the healer, Blessing of Sacrifice 6940 nearly; Astral Shift 64 s off | no row seen |

Key 49: the server stood for 4835 ms up to that moment (`tables/server.txt`): a direct database write of an open-world bot on map 2444 held every map, and the hits of that time landed together.
The threat of tank and member on the two killers at the death was not recorded.

## Open

- How often a refusal was right cannot be read from the rows: a refused cast has no outcome. Of 53 creatures that left the tank for a dealer, 15 followed that member's own cast at that creature.
- The healer draws 147 of the 200 creatures that left a tank: heals, melee and running effects on creatures the tank has not struck.
- Wind Shear by an ordered interrupt turns a Stormbound Mystic on the Shaman (10 of 53 dealer turns); orders are not judged by the picture.
- The processor time of the picture was not recorded: the round's script kept the `world_tick` timer alone. `tables/server.txt` has 141 bots, i1903wy had 72, so the two do not compare.
- The hold for a patrol that running effects would strike starts 3 s earlier; no patrol came by in the rounds to show it.
