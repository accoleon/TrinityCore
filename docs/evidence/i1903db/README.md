# i1903db: why Feast of Misery lands 8x the reference; the controller's plan for a forced gather pull (item 1903)

Base: slice/i1903cz d01b6e17040 (not yet on bots), linear. Staging: `../i1903cx/den-key24.stage` / `den-key2.stage` as is,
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
  11000565 (a waypoint patroller, path 24585501: joined route pulls 6-10 as an unplanned add in 18 parties) and 11000518
  (static, joined pulls 6-11 in 6). 11000504 is a patroller too (path 24585500) and joins the first gather (pull 1) in 16
  of 20, as the reference's first Spirit does (first seen 28 s, the reference lusts on it at 34 s).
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

(see the run tables below)
