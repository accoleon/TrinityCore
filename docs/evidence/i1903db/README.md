# i1903db: why Feast of Misery lands 8x the reference; the controller's plan for a forced gather pull (item 1903)

Base: run on slice/i1903cz d01b6e17040; rebased onto bots f431b5aa6ac (i1903cz and i1903da landed) after the runs, linear. Staging: `../i1903cx/den-key24.stage` / `den-key2.stage` as is,
fresh suffixes (waves P: pa-pi +24, pj +2; Q: qa-qi +24, qj +2), concurrent, one build, no GM command.

Readers: `feast.py DB RUN` (Feast of Misery channels: hits, targets, ticks, cast interval), `spirit.py DB RUN` (per party and
Spirit of Hunger fight: time from first hit to death, channels, hits, the party's damage share on it),
`../i1903cz/capacity2.py DB RUN` (decisions, wipes, killers, route pull at 30 min, bosses).

## 1. Feast of Misery 1238687 / 1238725 against the reference (Rq8vjW6TXLaMwYPA#1)

| | reference | ours (i1903cz run 7, 20 parties) |
|---|---|---|
| Spirit of Hunger maximum health (+24) | 40,748,257 (Warcraft Logs `maxHitPoints` on the Spirit, both units) | 40,767,760 |
| cast (begincast to cast) | 1.5 s | 1.5 s (`cast_ms` 1500) |
| Starvation Effigy 1238760 then Feast | Effigy, Feast 3.6 s later, both every 25.7 s (24.7-68.4) | Effigy first in 84 of 87 Spirits; Feast interval 25.7 s (p10 24.3, p90 26.9) |
| ticks per channel | 5 (1 s apart) | 5 (span 4.0 s) |
| targets per tick | 5 (the whole party) | 5 |
| hits per channel | 95 / 4 = 23.8 | 25 (median of 209 channels) |
| damage per hit (+absorbed) | 218-268k | 242k median |
| Spirits fought per party | 2 (lifetimes 34 s, 76 s) | 4 (median) |
| Spirit fights per party (re-pulls after wipes or resets) | 2 | 6 (median) |
| Feast channels per party | 4 | 18 (median) |
| hits per party | 95 | 386 (median; 65-547) |

The spell, its period, its targets and the SmartAI cadence match the reference: no fidelity defect in the Feast. The Effigy
does not start the Feast (the Spirit casts the summon and the Feast on one 25.7 s cycle) and does not raise its hits (25 per
channel against 23.8). The 4x per party (and ~2x per Spirit) comes from:

- **Two off-route Spirits.** The route holds Spirit 11000504 (route pull 7) and 11000625 (route pull 11). Ours also fights
  11000565 (a waypoint patroller, path 24585501: 18 `Group.pull.add` rows at route pulls 6-10) and 11000518 (static, 6
  add rows at pulls 6-11). 11000504 is a patroller too (path 24585500) and joins the first gather (pull 1) as an add
  (16 rows), as the reference's first Spirit does (first seen 28 s, the reference lusts on it at 34 s).
- **Re-pulls**: 29 Spirit fights ended without its death (wipes, resets), 2 channels each.
- **Time to die**: our Spirits die 80.8 s (p10 35, p90 175) after the first hit, against 34 and 76 s in the reference; the
  24 stored retail Den of Nalorakk logs (+2..+25) kill it in 17-85 s, the +20..+25 ones in 28-85 s (median about 50 s).

## 2. The Spirit's time to die

`spirit.py` on run 7: in the 79 killed Spirit fights the party put 0.41 (median) of its damage on the Spirit; 0.17 in the 29
fights that did not kill it. The stand-focus rule (`BotAITargetOrders.cpp` `stand_focus`: kill-first creatures in the stack's
cleave, then the summoner, then kill-first creatures away) applies only while a member stands at a gather's stand
(`AtGatherStand`); an off-route Spirit joining as an add is fought outside any stand, as an ordinary add. The Spirit's
health is right (above).

## 3. The forced pull's plan (`BotGatherCapacity`, the keystone lust in `BotRotationMgrResourceOrders`, the reserve)

Built (all generic, in the controller; the guide supplies no new fact):

- `BotGatherCapacity::Forecast` (every 5 s per run): each route pull of the current boss section still alive, split into
  packs as the gate splits them, projected alone with the party's model and state now; a pack failing alone is a forced pull
  ahead. Row `Group.pull.capacity result=ahead` (`forced_pulls` = `pull:creatures:kill/survival`). At +24 it names route
  pull 5 (5 creatures, 88.5/31.4 s) and 11 (the Spirit pack, 99/46 s), later 10 and 12.
- `Decision.Forced`; `BotGatherCapacity::ForcedFight` / `ForcedAhead`. The decide row's `plan`: `forced lust:<sated|ready|
  cooldown|none> reserve:release`, or `hold_for:<pulls> lust:<state>`, or `none`.
- Lust (`BotRotationMgrResourceOrders.cpp`, keystone trash): a forced decision qualifies the lust (at its stand's start when
  the chain has a stand), victim the forced creature of most health, unless a member is Sated. Row `keystone_lust at=forced|
  forced_stand`.
- The cooldown reserve (`BossReserveHolds`, rows gated `boss_reserve`): released in a forced fight (`why=forced_fight`), held
  for a forced pack ahead within the spell's cooldown at 6 yd/s (`why=forced_within_cooldown`).
- Group cooldowns (`GroupCooldownBlocked`, rows gated `group_cooldown_claimed`: Healing Tide Totem, Spirit Link Totem, Rallying
  Cry): out of a boss fight, held for a forced pack ahead within the cooldown (`Combat.cooldown.reserve why=forced_group_cd`).
- Crowd control on a pack member (Paralysis / Incapacitating Roar on the Earthwhisper Tender): not built. No lane holds a
  pack member out of a fight today, and Paralysis 115078 / Incapacitating Roar break on damage: at a stand the stack's cleave
  hits the controlled creature at once. It needs the stand to keep the controlled creature out of the cleave (a stand-spot
  rule) before a control order can hold.

Round 1 (5496671c2b2 + forecast fix b87355b4736: the above plus a hold of the guide's first-stand lust while a forced pull lay
before the guide's next lust pull) and round 2 (596afee7236: no guide-lust hold - the reference lusts at the first stand;
a held group cooldown goes once a member is under 50% health; a Spirit of Hunger fighting the party is the dealers' priority
at a stand or not) - tables below.

## Results: two +24 waves per round (9 parties + a +2 copy each, concurrent, 30 min from each key start)

| | cz run 7 (18, ya-yi, za-zi) | round 1 (18, pa-pi, qa-qi) | round 2 (18, ra-ri, sa-si) |
|---|---|---|---|
| wipes per party, mean (median, max) | 1.11 (1, 3) | 1.17 (1, 3) | 1.06 (1, 3) |
| where (route pull: wipes) | 1: 2, 2: 2, 4: 2, 10: 1, 11: 12, 12: 1 | 1: 5, 3: 1, 4: 2, 11: 13 | 1: 3, 2: 1, 4: 3, 11: 12 |
| deaths (Spirit of Hunger / Territorial Matriarch / Keen-Eyed Striker / Thornclaw Gatherer) | 166 (113 / 28 / 15 / 10) | 142 (101 / 17 / 9 / 12) | 165 (125 / 15 / 15 / 10) |
| route pull at 30 min | 12: 18 | 12: 16, 11: 2 | 12: 15, 11: 3 |
| The Hoardmonger (+24) | none | none | none |
| +2 copy: The Hoardmonger kill (key s) | 425 / 430 | 495 / 489 | 520 / 460 |
| Feast of Misery: hits / targets / ticks per channel | 25 / 5 / 5 | 25 / 5 / 5 | 23.5 / 5 / 5 |
| Feast cast interval | 25.7 s | 25.6 s | 25.9 s |
| per party (20, +2 copies included): Spirits / Spirit fights / channels / hits (median) | 4 / 6 / 18 / 386 | 4 / 5 / 16.5 / 366 | 4 / 5 / 15 / 296 |
| Spirit time to die, killed fights (median, p10-p90) | 80.8 s (35-175) | 75.2 s (53-142) | 72.2 s (42-149) |
| party damage share on the Spirit, killed / not killed | 0.41 / 0.17 | 0.47 / 0.17 | 0.44 / 0.23 |
| keystone lust (at, route pull: count) | route_pull 7: 18, stand 7: 2, route_pull 20: 2 | held 7: 18; forced 11: 12, 12: 3, 3/5/10: 1 each, forced_stand 4/6/7: 4 | route_pull 7: 18, forced 11: 9, 12: 1, forced_stand 7: 1, route_pull 20: 2 |

Major cooldowns per minute of forced decisions against other decisions (`cds.py`, +24): Healing Tide Totem 0.32/0.30 (cz) ->
0.31/0.11 (round 1) -> 0.38/0.20 (round 2); Rallying Cry 0.15/0.15 -> 0.12/0.06 -> 0.15/0.09; Avatar 0.81/0.97 -> 0.79/0.98 ->
0.88/0.98. The holds move the group cooldowns into forced pulls; round 1's held first-stand lust and Healing Tide Totem cost
the first gather (pull 1 wipes 2 -> 5) without saving route pull 11 (13).

Readings: the plan works as built (rows `ahead`, `plan`, `keystone_lust at=forced`, `reserve why=forced_*`), but route pull 11
still holds 12 of 19 wipes. The lust reaches route pull 11 in 9 of 18 parties (the first-stand lust leaves the rest Sated) and
does not change its outcome; a 30% damage gain for 40 s against an 80-240 s Spirit fight is too little. The Spirit pack loses
on damage: our party kills the Spirit in 72 s against the reference's 34 / 76 s, and its incoming outlasts the healer.

## Still open

- **Off-route Spirits**: Spirit 11000565 (patrol path 24585501) and 11000518 join route pulls 6-11 as adds; with them the party
  fights 4 Spirits against the reference's 2. The patrols' timing and the pull walk's avoidance of a patroller are the route
  lane's (its `Group.pull.add link=none` rows).
- **Party damage on the Spirit**: time to die 72 s; the gap is the damage dealers' rotation rates (i1903da's area).
- **Crowd control on a pack member**: not built (see above).
- `stand_ms` rows never fire at a stand of no kind (`BotPullApproachOrders.cpp` sets `StandAtMs` only for a kinded stand):
  the forced plan does not read `stand_ms`; not changed here.
- The forecast's arrival time is the straight distance at 6 yd/s (the boss reserve's pace); `Run.PullRoute.LastPull` stays 0
  in chained gathers (`from_pull` 0 in every `ahead` row), so the forecast tests every living pack of the boss section.
