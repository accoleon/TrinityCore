# Walk-out and stand orders on the controller's order board: raid finder Nek'zali (3470)

The controller's positions lane (`src/server/game/Bots/BotPositionPlanner.{h,cpp}`, world side `BotPositionOrders.{h,cpp}`)
plans two order kinds on the instance's order board (`OrderKind::WalkOut`, `OrderKind::Stand`, added at the end of the enum):

- **WalkOut**: the target of a `bot_encounter_walk_out` cast walks to a spot by the cast's end plus one second. A rule of 30 yd
  or more in an encounter with an arena: the edge spot (arena radius less 5 yd) farthest from every other member, on the
  stand's side of the no-go disk, within the run's reach; else the ring spot clear of the members. The world answers whether
  a spot is walkable (`BotAI::WalkOutSpotUsable`: floor, path, ground hazards). The short step of a short rule's cast at the
  caster's own tank stays per bot.
- **Stand**: per bot, its role's place for the stand rule: the tank the boss is on at `stand_boss_yd` + reach - 1 on the
  bearing; the other tanks and the melee a turn (0.2 rad steps) off the boss's back; the ranged and healers one slot each
  across their arc in guid order.

Bots acknowledge every order at the top of their encounter tick (`BotAI::AckPositionOrders`: accepted, refused dead /
stunned); the walk-out executor (`ExecuteWalkOutOrder`, under the WalkOut movement owner) also refuses range while it cannot
reach the spot in time and fires on arrival; the tank stand, melee rim and role stand use the order's place under the Stand
owner and fire when they stand there. The controller reads the outcome from the bot's position at the deadline (landed /
missed{range}; a melee slot within its melee reach of the boss), cancels a walk-out whose cast stopped, re-issues a refused
walk-out to its target with another spot (a stunned one once it moves; a dead one never), re-issues a missed or refused stand
after 10 s, and re-plans the slots when a member dies or the roles change (cancelled{other_order}). A walk-out takes its bot
off its stand until it closes. Where no controller plans the party, every layer keeps its own choice.

## The mechanic (boss script `boss_the_venomous_abyss.cpp`) and the reference

`spell_nekzali_possession_barrage` casts 1284103 at Nek'zali's tank; on each aura tick an echo flies from where she stood to
the target and bursts (1292034) on every player, weaker the farther the echo flew (75 % at 30 yd) and the farther a player
stands from the impact (floor 45 %). Others keep 12 yd clear of the target's spot (`BotHazard::NotePendingImpact`, per-bot
hazard escape, unchanged). The walk-out is the tank's: it carries the impact away from the raid and lengthens the flight.

Retail (`reference/barrage-per-cast.txt`, `scripts/ref_barrage.py` over `wcl-ref events 3470 --difficulty raid-finder
--ability 1284103,1292034 --kills 6`): first cast at 28.0 s (begincast), one target (the tank), four volleys on all 25.
Tanks that stayed (first burst +0.2-0.6 s) cost the raid 6.4-7.2 M per cast; tanks that walked out (+1.6-2.8 s: 29-50 yd)
5.2-5.6 M. Median per cast 5.50 M. No event carries x/y for these abilities.

## Runs

Stage `docs/reference/wcl/3470-raid-finder-nekzali-vNkXcCVTYx2p8BZD-3.stage`, five copies per side in one wave
(`scripts/multi_suffix.py`; `before.stage` ba-be, `after.stage` aa-ae). before = bots tip e0744adb08 (encounters 1-5),
after = c438bf9ab8 (encounters 6-10). Telemetry `--ref` per pull in `before/`, `after/`: its default reference file is now
YrXcwT3CxzbGtPQg#1 (156.1 s, one barrage cast), not vNkXcCVTYx2p8BZD#3.

## Results (`analysis.txt`, `ref-ratios.txt`, `roles.txt`, `unit-tests.txt`)

| metric | retail | before | after |
|---|---|---|---|
| kill time s (median; spread) | 156.1 (default ref) | 205.1 (201.9-210.4) | 196.6 (186.5-203.3) |
| deaths / kills | | 0 / 5 of 5 | 0 / 5 of 5 |
| Possession Barrage per cast (amount + absorbed) | 5.50 M (walked out 5.24-5.57) | 4.89 M (0.89) | 4.93 M (0.90) |
| Possession Barrage k/s | 49.2-53.5 in the 194-204 s retail kills (2-3 casts); 35.3 default ref (1 cast in 156 s) | 47.2 | 50.5 (0.94-1.03 of the long kills; 1.43 of the default ref) |
| barrage hits per kill | 200 for 2 casts | 190 | 190 |
| avoidable (1295085, 1288554, 1292899, 1294846) k/s | 71.5 (1779a's reference) | 33.0 | 23.3 |
| Hollowing Strikes k/s (ratio) | 5.7 | 7.3 (1.28) | 5.7 (1.00) |
| boss melee k/s (ratio) | 16.9 | 9.5 (0.56) | 8.9 (0.52) |
| Hungering Pyre hits per cast | 12.5-13 | 12-14 | 12-14 |

Orders (after): walk_out 10, all acknowledged, 10 landed (the tank reached its edge spot by the deadline), 0 refused;
stand 232, all acknowledged, final 167 landed, 29 missed{range}, 23 cancelled{other_order} (re-plans and walk-outs), 13
cancelled{window_closed} (the kill); none open without an outcome. Soak 133, all acknowledged, 127 landed, 6 refused{range}
and reassigned, 0 missed. Movement.owner.refused: only walk_out (8) over assist (3) at start_attack, before 436, after 431.

Uptime: the walk from issue to arrival is 4.0 s per walk-out order (the tank walks out with the boss following it) and 1.9 s
per stand order (most stand orders are issued to bots already near their place); that is the most each order takes off
target. Kill time did not get slower (205.1 -> 196.6 s median, within the before side's own spread at its low end).

The boss melee row (0.52-0.56) is below the band on both sides: it is the damage Nek'zali's swings do to her tank after
mitigation, not a placement mechanic this change moves.
