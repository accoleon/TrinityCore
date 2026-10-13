# item 468 - hazard cancels a quest cast

## Change (BotQuestMgr.cpp)
- Step tick (~:4057): `AvoidHazards` now runs BEFORE the `UNIT_STATE_CASTING` return; comment rewritten.
- `AvoidHazards` (after threat + escape point, before MoveTo): if casting, log
  `Bot '{}' cancels its cast of {} (spell id) to leave ground hazard '{}'` (CURRENT_CHANNELED_SPELL, else CURRENT_GENERIC_SPELL) and `InterruptNonMeleeSpells(false)`.
- A casting bot with no threat still returns false and waits out its cast. No new config key.

## Staging findings (read before re-running)
- Item-468 precedent hazard 'Northshire Vineyards Fire Trigger' = creature entry 42940 (aura 80175 via creature_template_addon), but its
  template faction is 35 (friendly): `BotHazard::Collect` skips `IsFriendlyTo(bot)` creatures, so it is NEVER a threat as shipped, and its
  spawns are in spawn_group 2 (dynamic scaling) so usually not loaded. For the run the slice world DB got `update creature_template set faction=14 where entry=42940`
  (slice DB only) and a temporary `.bots tmpcast <bot> <spell>` helper (cast + summon entry 42940 1.5 yd away). Both removed from code before the final build.
- Hazard avoidance only runs in the guide step tick, not in `UpdateRouteTravel`: stage a bot on a non-travel step. Recipe: level-1 human bot
  (`bots create Vinethree 1 1`, names have no digits), login -> 'Human Starter' accepts quest 28766 -> `character level Vinethree 20` online -> hazard + cast.
- Hearthstone 8690 re-cast was refused after the first use (cooldown); used Summon Imp 688 (6 s cast) as the long cast; Astral Recall 556 for the control.
- Pool: Bot.AutoLogin Min/Max had to be raised in the slice configs (70) or a hand-logged bot is parked as "beyond Max".

## Result (Bots.log, `bots` channel; Server.log has the same channel lines only if Appender routes it - here Bots.log)
```
Bot 'Vinethree' cancels its cast of 130092 (spell id) to leave ground hazard 'Northshire Vineyards Fire Trigger'
Bot 'Vinethree' avoiding ground hazard 'Northshire Vineyards Fire Trigger' (radius 3.0)
Bot 'Vinethree' is clear of ground hazards
```
Control (556 cast, no hazard): debug line `hazards 0 casting true` ticks, no "cancels", bot ended at the bind (cast completed).
worldserver --version: TrinityCore rev. 6b9d1d5a4bee+ ... (slice/hazcast468 branch); docker RestartCount restarts=0.
Raw Bots.log: stacks/evidence-archive-2026-10-13/docs/evidence/hazcast468/Bots.log md5 cf0c8c7e4ee32d5d5a44da59deaa97ce
