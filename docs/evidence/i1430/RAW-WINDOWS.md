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

## Gust sessile and the return to the boarding point (bots Whelpten, Whelpeleven, Whelptwelve, staged at step_order 226)

- `stacks/evidence-archive-2026-12-04/docs/evidence/i1430/bots-events-run3.sqlite` md5 `4cebf44f5c2970df6fcd95ed84490fba` -
  slice i1430 bot events (bot guids: Whelpten 100, Whelpeleven 101, Whelptwelve 102).

- Whelpten (build 987f60eef0, Gust sessile): 1, 12, 6, 1. Gust 194159 level 70, max hp 258735 (cast events 44816..44909:
  target_hp 258735 -> 229483 -> 131440 -> 13107, target_evading false); killed at event 44911 (18:34:27, 94 s after the
  first hit at 18:32:53). Event 44922 ride left why arrived_at_point at Haephesta (1738, 28, 312) - the guide's next point.
- Whelpeleven (build ec61fb0370): 1, 12, 6, 1; event 45892 left why arrived_at_point (the boarding point was not recorded:
  a spellclick summon seats the bot with no ride-leg seat event).
- Whelptwelve (build with the boarding point taken in DriveControlledVehicle): 1, 12, 6, 1; Gust credited at event 46847;
  event 46937 ride left why returned_to_boarding_point at (1561.8, -224.2, 127.0), ground 126 - set down on the training
  platform, then walks on (step 395 Haephesta).
- Whelpten turn-in: the guide stops at step_order 243 (step index 412, quest 65118: objective 422163 creature 182800 has no
  spawn, events 46867..46869), before step_order 288. Whelpten was re-staged with `.bots guide stage Whelpten 288 ...`:
  event 47023 Guide.quest.turned_in quest 70061 to npc 191768 at step index 473 (step_order 288), then step 474 opens.
