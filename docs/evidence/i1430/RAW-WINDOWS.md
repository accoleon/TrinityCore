# i1430 raw windows

- `stacks/evidence-archive-2026-12-04/docs/evidence/i1430/bots-events.sqlite` md5 `6ed6644c6460b72b8dd986245bd7084b` - slice i1430 bot events, bot Whelppal (staged at step_order 226).

Query (`events.sql`) gives the click credit and the Relentless Gust hold:
event 3763 Guide.interact.click entry 193979 result credited (spell_click, total 0 -> 1);
event 3764 Guide.quest.objective 429779 object 193979 0 -> 1;
event 4044 Guide.step.skip_unreachable 194159 held_by target_layer (on foot; no whelp vehicle).

## Whelp vehicle runs (bots Whelptwo .. Whelpnine, staged at step_order 226)

- `stacks/evidence-archive-2026-12-04/docs/evidence/i1430/bots-events-run2.sqlite` md5 `0485632f95631223052516cb3ce65b52` -
  slice i1430 bot events across the vehicle runs; query with `events.sql` (`:name` = the bot).

Per bot (max objective count reached; 429779 chosen, 429861 Weedlings /12, 429862 Pupstingers /6, 429870 Gust /1):
- Whelptwo (first vehicle build): 1, 12, 6, 0 - Gust hit once per 30 s (target skip), never killed.
- Whelpsix: 1, 6, 4, 1 - left the whelp beside the Gust platform with no exit of its own; Gust killed on foot.
- Whelpseven: 1, 6, 5, 1 - event 25289 Guide.interact.ride result lost found false (whelp gone, not by the bot).
- Whelpeight: 1, 12, 6, 0 - seated throughout, vehicle 46% hp; Gust not killed in the window.
- Whelpnine (final build a7fd1b867b): 1, 12, 6, 0 - seated throughout; Gust hit (Burning Bark 3, missile 5,
  Call of Life 7) but not killed in the 9 min window.
