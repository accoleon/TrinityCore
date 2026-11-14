# i1031 - Travel / Items / Group / Archaeology text log sites become BotEvent rows

- `moved-text.check`: one `log Bots.log "<fragment>" == 0` line per moved site (31); run with
  `tools/observe/observe <slice> check --since-boot docs/evidence/i1031/moved-text.check` - 31 passed.
- `sample-rows.txt`: rows and counts from the slice's bots-events.sqlite after one boot (bot Furybot, created on the slice, goal archaeology).
- `bot-events.md.patch`: the rows for `docs/bot-events.md`.
