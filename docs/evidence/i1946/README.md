# Target pick: creatures whose chase has no path to the bot

`BotTargetMgr::Decide` adds up, per creature, the time it is the bot's attacker with `CanNotReachTarget()` set and
excludes it at `Bot.Target.UnreachableMs`; 2 s in melee with a path starts the total over.

- `i1946-platform.stage`, `i1946-below.stage`, `i1946-stalled.stage`: a Fury warrior with a leveling bot's talents and
  gear at three spots around the creatures of quest 66249. `i1946.stage`: two bots with provisioned gear, whose
  exclusions all came from the older unhit rule.
- `exclusions.sql` / `exclusions.txt`: every exclusion of the final build and which rule made it.
- `rows.txt`: the cited rows.
  - No-path total: 5195, 5342, 6492 and 7216. Each follows two fights with the same creature; in 6492 another
    creature was fought between them. The bot starts no further fight with it.
  - Creatures that reach the bot are fought to death: 5054, 7147; 6852 is an excluded creature that attacked the bot.
  - 3504-3562 are from the build without the melee condition: a creature on an incomplete path (`path_type` 132)
    stalls 5 s with its flag clear in every fight, which started the total over. That fight did not recur on the
    final build; the condition is covered by the code only.
