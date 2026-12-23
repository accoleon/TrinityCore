# Walks back into marked areas, Nalorakk's barrier, squall shelters, defensives

Read offline from the eight stored keys of `docs/evidence/i1903mj` (raw paths in `RAW-WINDOWS.md`); one Mythic party staged at Nalorakk
(`nalorakk.stage`) on the built branch. No keystone party ran on this branch.

| file | content |
|---|---|
| `readers/replay.py`, `replay.txt` | the changed decisions over the eight keys: `replay.py PKDIR` |
| `hoardmonger-24.txt` | the first casts of The Hoardmonger in the seven +24 logs |
| `nalorakk.stage`, `staged.txt` | the staged check |

## Causes and corrections

- **Unsoaked Forceful Slam 1297797, bare Onslaught 1297793** (`boss_nalorakk_loa_of_war.cpp` `PlaceBarrier`): Zul'jarra's landing height was the ground
  under the spot. At (4977.5, -4819.5) the floor has a gap and the ground lies at -64.68 against the tank's -23.4 (`staged.txt`). She stood 41 yd below
  the tank: the slam's height check found nobody and Onslaught did not reach her. She now lands on the tank's floor. `AddOnslaughtHits` announced
  a fifth of the hit whether the barrier stood or not, so no projection was deadly; without a barrier the whole hit is announced.
- **Members that walk back into a marked area** (Poison Spear Volley 1247030, Pulverize 1240280): `BotAIFacing.cpp` `BeginFaceHoldStrafe` replaced the escape,
  and `BotAIHazard.cpp` took any running movement for the escape. The strafe now waits for the escape and its arc keeps out of strikes;
  the escape is under way only when the running movement ends at its spot.
- **A kick that carries into a marker**: `BotRotationMgrDsl.cpp` checked landings only outside melee range; `lands_in_strike` checks every charge.
- **Thunderstorm 51490 ordered against a hit under way** (`BotRotationMgrExternalOrders.cpp` `WallSpellsOf`): it stands in a `self_deadly` row, has the shortest
  recovery and was taken before Astral Shift. Push backs of `bot_peel_spell` are no longer walls; the row still casts it.
- **Tank and healer in different squall shelters** (Cryo Surge 1239871 death: healer 66 yd away for the whole squall; `BotShelterOrders.cpp` `Pick`): the tank
  takes a shelter the healer reaches in time when it reaches one; a member leaves its own shelter for the tank's when they lie over 30 yd apart.
- **Charge out of the stand** (`BotAIEncounterWalk.cpp`): a member charged a creature still running to the tank, 17 yd out. Refused as `comes_to_stand`.
- **A bearer that stepped and turned back every tick** (`BotAICarried.cpp`, seen in the first staged fight): once due, the walk to the spot goes on.

The Hoardmonger's script is right: see `hoardmonger-24.txt`. No change.

## Events to read in the next full keys

`Zul'jarra leaps` with `ground` far from the landing height, then `Forceful Slam ... hits` at least 1; `spacing.posture` `escape_kept`; `avoid.hazard`
`escape_again`; `strafe_for_cast` `strike_near`; `rotation.cast` `lands_in_strike`; walk skip `comes_to_stand`; `shelter.target` `via` `healer` or `tank`;
defensive orders of 51490: none; one `carried_leave` per aura.
