# Target pick: creatures whose chase has no path to the bot

`BotTargetMgr::Decide` adds up, per creature, the time it is the bot's attacker with `CanNotReachTarget()` set and
excludes it at `Bot.Target.UnreachableMs`.

- `i1946.stage`: two ungrouped bots on the kill objective of quest 66249, `./stack.sh stage <slice> <file>`.
- `exclusions.sql` / `exclusions.txt`: every BotTargetMgr exclusion, the no-path chase rows of its spawn and the
  bot's engages of that creature afterwards (none).
- `rows.txt`: the cited rows. Row 2275 is the exclusion after chase row 1693; rows 1988 and 2127 are creatures
  that reached the bot and died.

Exclusion is per creature GUID, so a respawn of the same spawn is measured afresh.
