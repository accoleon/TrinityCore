# i1918b: shelter as a lane of BotInstanceController

Items 1918 (step 7), 1590 and 1361; `slice/i1903dv` (Sentinel of Winter, item 1903) is merged in. Offline runs: build, boot, unit tests. No party has run this code.

## Old function to new home

| `BotDungeonMgr` (`BotDungeonMgrShelter.cpp`, deleted) | `BotShelterOrders` |
|---|---|
| `UpdateShelter`: phase, lead, choice of spot | `Plan` (map worker, every 100 ms) |
| `UpdateShelter`: walk, hold, arrive and hold rows | `Execute` (the member's update) |
| `ShelterOwnsMovement` | `OwnsMovement` |
| `ShelterTankSpot` | `TankSpot` |
| `ShelterSpot` | `MemberSpot` |
| `ShelterSeeking` | `Seeking`, `PartySeeks`, `Active` |
| `ShelterLeaveHolds` | `LeaveHolds` |
| ellipse tests | `BotShelterPlan::InEllipse`, `ShelterAt` |

State moved: `Run::Shelter` (`ShelterState`) is now `BotShelterOrders::State` on the controller, one `Party` per group. A
member's spot is an order of kind `shelter` on the order board (`Group.controller.order` rows).

Differences in the first commit: the tank picks first in every plan (before: whichever member updated first); phase rows
come from the tank or the first living member; the state stays with the instance's controller.

## The rule

Avoiding a ground hazard outranks shelter (`BotShelterPlan`). Every plan checks the member's spot and the walk to it:

1. a hazard-free part of its shelter, nearest the preferred spot;
2. another ellipse of the same shelter, then the nearest other shelter reached before the wind ends;
3. else it waits outside the hazard and looks again every 500 ms.

A walk that would enter a hazard goes round it by a waypoint. The hazard escape of a member with a shelter order walks to
that order's goal when the goal is clear. Clearances in yards from the hazard's edge: escape starts 1.0 < walk 1.1 <
escape ends 1.5 < spot kept 1.75 < spot chosen 2.0.

Pulverize 1240280 had no `bot_hazard_spell_area` row, so bots did not see it; it has one now. The area a member's own victim
is casting counts for its shelter spot, so the Avatar's melee and tank do not shelter inside it. No unit test covers that
own-victim case: it is in `ViewOf` and `UpdateCombatHazardAvoidance`, which need a server.

`tests/game/BotShelterPlan.cpp` simulates a member at 60 ms updates with item 1590's Snowdrift and patch 7. An order that
ignores the hazard gives more than 10 hazard/shelter turns in 300 updates; the new choice gives at most 1. The
simulation is a model of the escape, not the server's escape code.

## Harsh Winds (item 1361)

- Sheltered 1233904 ends as the player leaves the patch, with no stay after it. The video reading gives 2-5 s; the logs of
  five runs rule it out (`ref-ring.txt`): 41 of 115 Sheltered stays last less than 2 s (shortest 0.02 s), Harsh Winds follows the
  end of Sheltered by a median 0.07 s, and one player never has both for more than 0.21 s. Sheltered for 3 s with the wind
  back at once would show both together for 3 s.
- No Harsh Winds inside The Winter Squall's Harsh Winter ring (aura 1309964).
- Loa Speaker Nanea says broadcast_text 297481 once per instance when the first player enters Enduring Winter. Conversation
  id 921924 is private; the client playing it has not been checked.
- Open: the dream grass at the area's edge. The reference does not record its outline.

## The Winter Squall's ring as a shelter

Areatrigger 44242, 10 yd round the Squall 250478, order 9 while the Squall fights. What it costs, before mitigation
(`ref_ring.py`, `ref-ring.txt`; four runs with both effects):

| | per second |
|---|---|
| ring, 1309964 (a tick every 2 s) | 87k-155k |
| Harsh Winds, 1252825 (a tick every 1 s) | 143k-288k |
| ring / Harsh Winds | 0.52-0.61, median 0.54 |

Each of the 25 players stands in the ring for most of the fight: median 30.0 s, 20.3 to 37.2 s; 20 of them in one stay. So
the ring is the better place in a wind, and the only one from which a caster reaches the Squall.

**The shelter's own effect.** `BotShelterEllipse::Effect` holds the guid of the area effect a shelter consists of; the instance
script sets it. `BotShelterPlan::ShapesFor` leaves that effect out for a spot in that shelter and keeps it as a hazard for every other
shelter and for a waiting member. The hazard escape leaves it out for a member whose order goes there (`ShelterEffect`). An order
whose shelter is gone or has moved off its spot is replaced (reason `need_gone`).

**Between winds.** The scan reports the ring as a hazard (Harsh Winter 1309947, radius 10). The sets i1903df, i1903dg and
i1903dj have no event near the Squall: their parties ended before it. The older sets that reach it (`ring-escapes.sql`, `ring-escapes.txt`):

- i1246: 15 escapes by 12 bots out of the ring, most of them 12 yd from the Squall.
- i1349 (6 escapes over its passes, the longest 1.6 s; the pass 4 archive holds the pass 3 rows too) and later (none): ranged bots closing on the Squall are left alone (`InterferenceCloseKeeps`), and a melee bot's escape was refused
  because no spot outside the ring kept its victim (15 `escape_too_far` rows of 8 melee-range bots in pass 4).
- 0827c9a2506 (2026-12-19) lets a melee bot leave melee for a lasting ground area. No archive with a Squall fight is newer. By the code,
  the tank and melee now walk out of the ring and the chase brings them back.

The rule: an area that blocks targeting across its edge and holds the member's victim (its tank's, when it has none) is no hazard to
it (`BotHazard::GetFightArea`, applied where the scan becomes one bot's hazards, so every layer agrees). An escape from another effect
prefers a spot inside that area; when the effect covers all of it, the member leaves.

Offline tests: the ring as the only shelter in reach; the ring on the way to another shelter; a Snowdrift inside the ring; a caster at
the Squall between winds (with the ring as a hazard it turns more than 5 times in 30 s, without it 0). They run on plain
values: `GetFightArea`, `ViewOf` and the escape itself need a server. Known limit: when an effect's edge reaches the
Squall itself, the model's caster closes back into it and escapes again (3 turns in 30 s, then it settles).

## Merge with slice/i1903dv

Its Harsh Winds change is dropped for the one here; its shelter ellipse stays. New ids for this set's SQL:
`2026_12_21_05_characters_bot_hazard_spell_area_pulverize`, `2026_12_21_11_world_den_of_nalorakk_enduring_winter_line`.
The generated boss-event SQL (`2026_11_14_02`) matches the scripts.

## What a later party run checks

- At The Winter Squall: no `Combat.avoid.hazard` row `what=ground` with spell 1309947 on a member fighting it, in a wind or between
  two; the tank, melee, ranged and healer all inside 10 yd for the fight (reference: median 30.0 s in the ring).
- In a wind during that fight: `Dungeon.shelter.target` with `order` 9, no Harsh Winds 1252825 damage on a member in the ring, and the
  script line `stands in the Harsh Winter ring`.
- Snowdrift 1266178 or Pulverize 1240280 at the Squall: the member leaves the effect, to a spot inside the ring when one is free.
- Sheltered gone and Harsh Winds on within 0.25 s (one script update) of leaving a patch in a wind.

- `Group.controller.order`, kind `shelter`: a re-pick has `replaces` set and reason `hazard`; no member shows a run of them.
- `Dungeon.shelter.target`: `result` picked, wait or none; `via=hazard`, `round`, `hazards`.
- `Dungeon.shelter.hold`: `why=hazard_covers` is a member waiting outside a hazard.
- Bot move rows: no `hazard` / `dungeon_shelter` alternation at 60 ms steps.
- No damage or slow from Snowdrift 1266178 and no Pulverize 1240280 stun on a member holding a shelter.
- Exposed share of winds 2+ against item 1586's 7.6%. The share no longer counts time inside the Harsh Winter ring.
- Open from item 1590: members arriving 1-1.8 s after the wind begins (the leave gate's lead time). Not changed here.

`boot.check` reads the SQL back: `observe <slice> check`.
