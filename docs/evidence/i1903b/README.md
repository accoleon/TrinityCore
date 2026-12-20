# i1903b - Nalorakk Mythic and Mythic Keystone kit (item 1903)

Design (from DB2 and docs/reference/den-of-nalorakk-behavior.md, Warcraft Logs run 26582959):
- Cycle: `src/server/scripts/QuelThalas/DenOfNalorakk/nalorakk_mythic_cycle.h` - first Echoing Maul 5 s after the pull, then
  Maul 0, Overwhelming Onslaught +8, Forceful Slam +18, Maul +25, Onslaught +33, Slam +43, Fury +49, period 65 s; no
  Forceful Roar. Time-driven (retail gaps are fixed to 0.1 s across 7 casts, Fury 65.0 s apart); the energy bar is derived
  from it (`EnergyAt`, full at each Fury, 16 at the pull). Normal keeps the energy timeline.
- Overwhelming Onslaught: 1243569 (instant, effect 0 dummy on Zul'jarra) -> she leaps 4 yd behind the tank on the
  Nalorakk->tank line and raises Defensive Stance 1261776 on landing (a channel her movement interrupts:
  ChannelInterruptFlags 0x1018); 1297792 7 s cast on her; its 3 s aura ticks 1297793 (Nalorakk, 100 yd, effect mechanic 33)
  each second; before each hit, players behind her (120 degree cone away from Nalorakk, 20 yd) carry 1261781 (-80% from
  mechanic 33; areatrigger 40192 has no create properties row); the final tick casts knockback 1297794 and Stunned 1297796.
- Forceful Slam 1297797: 5 s cast at Zul'jarra's position, 6 yd; no player hit -> Zul'jarra casts Demoralizing Scream 1262253.
  The spell names no damage split, so none is applied.
- Not in Mythic+ logs, not built: 1243585/1243590 (the Echoing Maul -> Onslaught damage amp on the main target).

Files: `round2-cast-timeline.txt` (copies d, e, f vs the retail table), `nalorakk-mythic.check` + `.out` (copies h, i),
`den-nalorakk-mythic.stage` (party; round 2 gear `mplus 20`). Raw windows: RAW-WINDOWS.md.
