# Travel.flight.leg / Travel.navlink.cross on slice-837

Binary: slice/slice-837, source = commit 4c88190438 (built from that diff before the commit; banner `7a290bd05c3c+`).
Bot A = `Taxiwar` (human warrior, `.bots create Taxiwar 1 1`, mode staged), `Bot.EventLog.Level = 1` (slice conf default).

## Staging
1. taxi: `.character level Taxiwar 5`; `.bots place Taxiwar 0 -9436 87 57`; `.bots goal Taxiwar questing`;
   `.bots guide stage Taxiwar 8 Leveling Guides\Classic (1-70)\Eastern Kingdoms\Elwynn Forest (1-70)`.
2. fly: `.character level Taxiwar 20` (Bots.log: `learned skyriding (spell 376777 ...)`); `.bots place Taxiwar 0 -9436 87 57`;
   `.bots moveto Taxiwar -9067 -44 88 300 fly` -> `moveto arrived ... 10162 ms`.
3. nav link: the questing goal boarded a second 582 -> 2 taxi after stage 2; the first `.bots place` to map 654 landed
   while that flight ran, the flight carried on along the map-0 node bearing on map 654 and the questing goal then
   stopped the bot (`route stop: no_route` from map 654). Staging for 3: `.bots goal Taxiwar none`, `.bots resume Taxiwar`,
   wait until `characters.taxi_path` is empty (after `saveall`), then `.bots place Taxiwar 654 -2202.6 2582.7 18.6`;
   `.bots moveto Taxiwar -2227.0 2564.7 8.7 120 steer` -> `moveto arrived ... 3799 ms`.

## Observable (acceptance.sql -> acceptance.out)
Rows 1-2 stage 1 (taxi boarded 582 -> 2, hop_action edge_kind 11); rows 3-4 stage 2 (fly launched, landed with
`from_target_yd`); rows 5-6 the questing goal's own fly leg back; rows 7-8 the questing goal's second taxi;
rows 9-11 stage 3 (navlink.cross hop, steer.nav_link hop, navlink.cross crossed at 3.0 yd).

## Moved lines absent
`observe slice-837 logs --log Bots.log --since-boot --match count --grep "TryFlyTo|travelling by air|flight blocked|flight not worth it|landed at|stale taxi path|taxi flight reached the map boundary|\[nav_link\]"`
-> 0 for every alternative (exit 1).

## Live plan queries on the slice store
vplan 2 (hop_action edge_kind 11 minus boarded taxi legs, current run) = 0; vplan 3 (steer nav_link hop minus
navlink.cross via=steer hop) = 0.

## Root docs
`root-docs.patch` - `git apply` from the repo root: `docs/bot-events.md` 'Events written' gains both events,
`docs/structured-log-design.md` Travel row names the payloads.
