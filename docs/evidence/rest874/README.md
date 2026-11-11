# rest874 - a rest drops a victim the bot never fought

Slice slice-i874, rev f5725d568b. Paul is absent from the slice's characters DB; the staging bot is Fanley
(guid 10, paladin, level 14). Staging: `.bots teleport Fanley -11155 512`, `.bots target Fanley victim rest 60`
(19:17:38 UTC: victim Mercenary entry 42656 at 20.8 yd, in combat 0), `.bots set Fanley hp 35`,
`.bots set Fanley power 0 419` (mana 32%; console returned 19:17:43 UTC).

- `rest-events.txt` - Combat.rest start/end events (rest lines are events since item 832): rest 2 opened by gm at
  19:17:38.404, ended 19:18:39.146 with `"food":true`, `"recuperate":true`.
- `bots-lines.txt` - the raw Bots.log lines cited (RAW-WINDOWS.md gives their numbers).
- `acceptance.check` / `acceptance.check.out` - `observe slice-i874 check --since-boot`.

The food line (719) logs mana 100%: it fired after the hp set and before the power set, so under 5 s after hp 35.
