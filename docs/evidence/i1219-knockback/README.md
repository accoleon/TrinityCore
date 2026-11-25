# Item 1219 step 3: bot knockback

Cause: `Unit::KnockbackFrom` sent SMSG_MOVE_KNOCK_BACK to a bot session (no client), so the bot never moved.
Change: a bot that is its own mover takes `MotionMaster::MoveKnockbackFrom` (EFFECT_MOTION_TYPE spline, MOTION_PRIORITY_HIGHEST,
mmap raycast destination). Nothing clears the bot's movement first: the spline outranks the chase / point generators, which stay
below it and resume when it ends; the cast is not stopped (a client knockback does not stop one; a movement-interruptible cast
ends through Spell::Update's own moving check). `Spell::EffectKnockBack` passes its spell id.
Observable: Bots.log `Bot 'X' knockback spell S origin ... speedXY ... from (...) to (...) dist D` and, from the bot's AI tick,
`knockback_landed landing` (flight time + 150 ms) and `after_2s`; events `Combat.knockback.started` / `Combat.knockback.landed`.
Run: one finder party (Ka*) at the Sentinel (4587.1,-5213.5,52.18) and the Hoardmonger (4242.4,-5250.6,109), `boss.sh ... -6 0`.
Results: `readback-table.txt` (one row per readback: start->dest, landing position, dest_dist, z vs floor), `acceptance.check` /
`check-result.txt`, `bots-lines.txt`; raw windows in RAW-WINDOWS.md.
Frozen Tempest's script push (spell 0) is speedXY 4 / speedZ 2 = 0.83 yd per push (`2 * speedZ / 19.29 * speedXY`), under the 3 yd the
acceptance asks: the constants `TEMPEST_KNOCKBACK_XY/Z` in boss_sentinel_of_winter.cpp are the limit, not the bot path.
