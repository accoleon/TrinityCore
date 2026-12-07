# i1553: saved SPELL_ATTR15_AURA_HAS_SEPARATE_STACK_DURATIONS aura hangs the map thread on load

Staging: `.bots create Rogtest 1 4`, `.character level Rogtest 20`, `.bots spec Rogtest outlaw`, `.bots goal Rogtest none`,
`.bots teleport` beside Northshire Training Dummy 44548, `.bots cast Rogtest 193315 creature:44548` x4 (combo points),
`.bots cast Rogtest 315341 creature:44548`, `.bots logout Rogtest` -> character_aura 315341 stackCount 1 maxDuration 10000 remainTime 7614.

- base 772d829e2e: `.bots login Rogtest` -> `World Thread hangs for 60001 ms, forcing a crash!`
- fixed 5718c041db: the boot logs Rogtest in with the same row; the aura has 2515 ms left 5 s after login, is absent after it, and no hang follows in 75 s.
  A fresh cast (4813 ms left) also expires on time. `acceptance.check`: 4 passed.
