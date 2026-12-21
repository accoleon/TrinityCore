# docs/bot-events.md rows of this branch (item 1903)

The root `docs/bot-events.md` is the main session's; these are its rows as this branch's code emits them.

New row (beside `Combat.heal.cast`):

| `Combat.heal.projection` | by a party healer, once a second in combat, one row per alive party member on its map, while `Bot.Heal.IncomingPredict` is on: `member`, `member_guid`, `now_pct`, `projected_pct`, `loss_pct` (max of `rate_loss_pct` and `due_pct`), `rate_loss_pct` (the window's damage rate x look-ahead, health applied), `due_pct` (the events on the health scale: (`cast_pct` + `melee_pct` + `arriving_pct` + `periodic_pct`) x `health_share` + `stagger_pct`), `melee_pct` / `swings` (the attackers in reach, before absorbs), `arriving_pct` / `arriving` (the attackers on the member out of reach, their swings after their arrival and how many arrive within the look-ahead), `periodic_pct` (the enemy periodic damage auras' ticks left inside the look-ahead), `stagger_pct` (the member's own periodic damage ticks: a Brewmaster's Stagger pool), `cast_pct` (cast bars and predicted casts), `health_share` (applied / (applied + absorbed) of the member's 5 s window), `heal_rate_pct_per_sec`, `look_ahead_ms` (`Bot.Heal.PredictMs`), `party_incoming_6s_pct` (the gate `party_incoming_pct(6000)`), `pack_arrivals_3s` (the gate `pack_arrivals(3000)`) |

Changed rows:

| `Combat.heal.cast` | ... with `Bot.Heal.IncomingPredict` on also `loss_pct`, `rate_loss_pct`, `damage_rate_pct_per_sec`, `look_ahead_s`, `due_pct` (the events on the health scale, as `Combat.heal.projection`), `heal_rate_pct_per_sec`, `predicted`, `arriving_pct`, `arriving`, `periodic_pct`, `stagger_pct`, `health_share` ... |
| `Combat.timeline.group_cooldown` | by the bot: `spell`, `spell_name`, `members_deadly`, `members`, `threshold` (`Bot.Timeline.GroupCooldownMembers`), `healer`, `window_ms`, `order_id`, `party_incoming_6s_pct`, `pack_arrivals_3s` - the window's one group cooldown claim |
