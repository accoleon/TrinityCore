# docs/bot-events.md rows for item 1294

The worktree carries no `docs/bot-events.md` (it is the root repository's); these are the rows for the
root file, in its table style, beside `Combat.rotation.cast_refused`.

| `Combat.rotation.pool` | `what` (open / close); open: `strategy`, `spell` (the rule's spell), `cast_id` (the spell cast: an override's resolved id), `line` (the rotation rule), `power` (the short power type), `power_now`, `cost` (`CalcPowerCost`, the bot's modifiers counted), `regen` (the power's regeneration per second, `Player::GetPowerRegen`), `expected_ms` ((cost - power_now) * 1000 / regen; 0 with no regeneration); close: `spell`, `cast_id`, `line`, `waited_ms`, `outcome` (cast: the pooled rule cast; rule_dropped: the rule stopped matching or another rule cast; combat_end: the walk ran out of combat) - one span per wait of a `cast ... pool` rule whose gates pass while the bot lacks the spell's power: the tick ends on the rule, no NO_POWER `cast_refused` row is written |

Changed rows:

| `Combat.rotation.cast` | ... `override`: one row per accepted override cast (`spell`, `cast_id`); under `Bot.Rotation.Debug` one row before every attempt instead |
| `Combat.rotation.cast_refused` | ... `again` = true on an override cast's later refusals, under `Bot.Rotation.Debug` only (without it an override's refusals follow the same throttle as any spell: NO_POWER one per 5 s bucket, others one per (bot, spell)) |
