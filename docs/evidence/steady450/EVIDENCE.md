# steady450 - Skyriding.SteadyFlightSpeedPct

Key `Skyriding.SteadyFlightSpeedPct` (int, 0 = off, 0..2000). In Unit::UpdateSpeed MOVE_FLIGHT, mounted branch:
a player with aura 404468 gets `main_speed_mod = max(main_speed_mod, key)`. UpdateFlightStyleAura re-runs
UpdateSpeed(MOVE_FLIGHT) when it adds/removes 404468.

Measured on the server (temporary TC_LOG_INFO line at the end of UpdateSpeed, since removed), bot Furybot
(level 80, riding 375, Black Proto-Drake 59976, Dragonblight map 571, MountCapability aura 86461 = +420%):

- key 830: `TMPDEBUG450 Furybot flight rate 9.3 yd/s 65.1 mounted true steady true stack_bonus 1 main_mod 830`
  (7 * 9.3 = 65.1 yd/s, stack bonus 1.0)
- key 0 (restart): `TMPDEBUG450 mounted, steady true speed 36.399998 ... a86461 true` (7 * 5.2, Master riding +420%)
- `reload config` alone does not recompute an already-mounted player's speed (next mount/area/aura change does).
- No `Missing name` or key warnings in Server.log; DBErrors.log has pre-existing content (slice DB), none mentioning the key.
