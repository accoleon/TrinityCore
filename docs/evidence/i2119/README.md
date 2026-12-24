# Arena quest progress bar: fighters and sporegliders

`sql/updates/world/bots/bots_2_data_harandar_grudge_pit_fighters.sql` makes 243771-243774 and 243780 hostile
(faction 14, ContentTuningID 3087, HealthScalingExpansion 11) and spawns them, guids 99988001-99988009.
The five entries leave the faction list of `bots_2_data_creature_faction_zero.sql`.

Estimates: the position of 243773 (LoreWalker has none; the guide hunt point is off the navmesh, the spawn is 1 yd
beside it) and the 60 s respawn of the four fighters. The sporeglider respawn (30 s) and the other positions are
LoreWalker's.

## Files
- `grudge-pit.stage`: two solo level 86 bots (frost mage, fury warrior), `gear provision dps mythic`
  (item level 78-82, what level 80 quest gear gives).
- `run-report.py`, `run.txt`: per bot from `step open` of Zygor step 21 to the turn-in, read from the bot events.
- `ground.txt`: `.bots teleport` without z at each spawn's x/y; the reply's z is the server's ground height.
  Largest difference to the file: under 0.1 yd (99988003 was set to the reply's 913.13 after the run; it stood at
  913.47 during it).
- `RAW-WINDOWS.md`: the raw logs.

## Result
Both bots turned the quest in: Durgan after 641 s, Ellane after 796 s. Both bars ended at 105.
No `mechanic_skip`, `skip_unreachable`, `step_timeout`, GM credit or `.bots quest complete`. No respawn wait was
recorded on the kill step. Deaths: Ellane 5, Durgan 11 (4 of them revived at the graveyard), most to other
creatures around the arena. Two fights with 243776 ended `evade`.

A first wave with `gear provision dps normal` (equipped item level 24-30) was stopped: the bots were far below the
level of the area and the mage's step ended `step_kills_bot` after three deaths.

The next quest's talk step (Zygor step 23) ends `objective_no_credit` for both bots; that quest is not covered here.
