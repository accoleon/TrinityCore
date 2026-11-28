# Item 1266 run 2: Echo of Nalorakk avoidance and interception

Staging: run 1's (`../i1266-echoing-maul/`): 45 level-90 bots (parties9.sh), slice bots.conf `Bot.Dungeon.QueueWithoutPlayer = 1`,
`Bot.Dungeon.PartiesPerDungeon = 9`, `reload config`; nine finder parties play Den of Nalorakk Normal from step 0.
A round ends with `QueueWithoutPlayer = 0` + `reload config`. `stage.check` is the clean-state gate before each round,
`acceptance.check` the acceptance.

## Changes (slice/slice-i1266)

- characters `bot_hazard_creature_reach` (247301, 10 yd, still only) and `bot_hazard_creature_charge` (247301 runs at
  Zul'jarra 246409 while its summoner has 1243002; intercept 3.5 yd, stop 4 yd): `2026_11_28_02_characters_bot_hazard_creature.sql`.
  The client data has no radius for 1255570's area trigger 39748, so the reach is the script's ECHO_SLASH_RANGE.
- characters `bot_boss_arena` (246404: centre 4996, -4849, radius 28): `2026_11_28_03_characters_bot_boss_arena.sql`;
  measured with `arena-extent.py` on data/mmaps map 2825 (largest navmesh floor disc 30 yd, kept 2 yd inside).
- BotHazard ScanWorld reports a still reach-row creature as a ground hazard (`Combat.avoid.hazard what=reach_seen`
  once per sighting). A data-row hazard, and any hazard in a boss encounter (`BotAI::InBossEncounter`: the victim is a
  dungeon or world boss, or the instance has an encounter in progress), whose escape keeps no victim hold is escaped
  with the relaxed bound (ranged / healer: casting reach of the victim; melee and the tank: no hold).
- `BotAI::UpdateChargeBlock` + `BotHazard::PlanChargeBlocks`: the party's non-tank bots take spots on the charging
  Echoes' paths from one shared plan (250 ms); the cover pass gives each blocker the spot that stops the most runners it
  reaches ahead of (`what=block` / `block_end` / `block_plan`).
- The marked bot's drop keeps earlier Echoes out of their reach, the members out of the reach (else out of the area),
  and ranks spots farthest from Zul'jarra first.
- In a boss encounter the ranged / healer stand (`UpdateStandSpot`) is a spot in their band of the boss
  (Bot.Combat.RangedDistance / Bot.Heal.Range, no nearer than 0.8 of it) and apart from every member by more than the
  largest spell-area radius (8 yd) plus 1, inside the arena row; the move does not wait for a cast and cuts one with
  more than 500 ms left (`what=cancel_cast source=boss_band`). `boss_stand_sample` and `arena_sample` lines.
- boss_nalorakk_loa_of_war.cpp: the Fury end check starts at the charge's arrival (FuryImpact), not 1 s after the cast:
  it removed 1243002 before the Echoes were sent (round a, i3: start 1469322, ends 1470325, Concussive Shock 1470715).

## Rounds

- round a (3bad339b9b): stopped after the first fights; the Fury race above left most Furies without 1243002 while
  the Echoes charged, so blocks ran in instances 1-2 only. `round-a-maul-tally.txt`, `round-a-events.txt`.
- round b (5dd541d72a, one blocker per Echo): `round-b-maul-tally.txt`, `round-b-events.txt`, `round-b-slash-origin.txt`,
  `reach-seen.txt`.
- round c (cd2b56c52e, the cover pass): 0 defeats in 9 fights, 3.75 reached per Fury; 160 of 256 blocks late (the
  blockers walk from the arena as the Echoes run). `round-c-*`.
- round d (8a28bd7ffc, the acceptance round: `bot_hazard_creature_charge.prepare_power_pct` 80 puts the blockers on the
  paths 5 s before Fury): 1 of 9 parties cleared Nalorakk (instance 7, 3/3, 2 wipes); 4 stood down on the wipe policy
  (1, 2, 5, 8), 4 were still in recovery when the round was stopped at 42 min (3, 4, 6, 9). Pooled over 13 fights:
  Spectral Slash 340 (1.22 per member per fight-minute; run 1 725 in 25 fights, 1.87), reached Zul'jarra 238 over 78
  Furies (3.05 per Fury; run 1 2.57), mark expiries with no other player within 8 yd 233/339 (run 1 358/407).
  `round-d-*`.

Tallies: `maul-tally.py <Server.log>`, `slash-origin.py <Server.log>`, `run2-events.py <sqlite> --since-ms T --until-ms T`,
`reach-seen.py <sqlite> <Server.log> --since-ms T --until-ms T` (raw files: `RAW-WINDOWS.md`).
