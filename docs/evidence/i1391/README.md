# i1391: dry wait point beside Baron Ashflow's lava spawn

Organic runs on slice-i1391: bots teleported to (3459.5, -1295.8, 104.7) on map 2444 and staged at
step_order 127 (index 219, the walk-in row) of the Intro & The Waking Shores (Full Zone) guide, then left to
play step 220 (kill Baron Ashflow 192274, item 194548 for quest 66112).

- `step220-counts.sql` / `.txt`: one row for each step-220 window (Guide.step.open to done/failed) from
  logs/worldserver/bots-events.sqlite. The columns are the Hazard.liquid.step_out count, the
  Combat.damage.taken count for spell 372339, the ticks after the bot's engage on 192274, the deaths, and
  the Guide.step.bound wait_respawn count. A bot that was open across a restart has overlapping windows.
- `credit.check`: quest 66112 objective 0 (item 194548) credited and no bot_stopped row for the run's bots.
  Run it with `observe slice-i1391 check --since-boot`.
