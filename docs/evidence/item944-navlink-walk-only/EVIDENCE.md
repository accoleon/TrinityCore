# item 944 - open-world nav-link crossing walks `walk` links on non-instance maps only

Change: `src/server/game/Bots/BotSteer.cpp` `PlanNavLink` returns false on an instanceable map and drops every
link whose `kind` is not `walk`; the hop line reads `[nav_link] Bot '<name>' hops link <id> kind <kind> (steer:<caller>) ...`.
Binary: built from the tree whose content is commit b67f1a8409 (banner `40294e64e6e2+`, the dirty build of that diff).

Links (slice `bot_nav_link`, verified = 1): 1, 2 = map 33 climb; 3 = map 654 ship 1 walk; 4 = map 654 ship 2 walk.

## A - map 33 (SFK), bot Halsey, all staging via `.bots teleport` + `.bots moveto ... 60 steer`
- run 1 02:41:52Z: at link 2's from-mouth (-250, 2117.75, 81.3) -> (-243.9, 2117.75, 87). MoveTo ran (caller moveto):
  `walk_reject` direct knee_hit (event 73), then a leg (74) - the stalled crossing was asked and declined.
- run 2: link 1's from-mouth (-253.7, 2130.9, 75.3) lies inside area trigger 2406 "Shadowfang - South Fall Target"
  (a box down to z 77.2): two teleports there were ejected to map 0 at once (`enters area trigger 2406`, then
  MAP CHANGE 33 -> 0 options 0x2). Run from link 1's other mouth (-256.1, 2117.1, 81.3) toward (-253.7, 2130.9, 75.3)
  instead (the link is bidirectional): 02:49:33Z, leg event 195, caller moveto.
- 0 `hops link (1|2)` lines, 0 `Travel.steer.nav_link` events on map 33 (events.txt).

## B - map 654, bot Halsey (goal none, so no guide route plans out of 654); moveto sets ImmuneToNPC at its start
- ship 1 02:53:29Z: from (-2102.6, 2682.6, 18.3) to Captain Anson 36397's spawn (-2100.52, 2691.79, 1.4): hop link 3
  kind walk, leg 2 walks the stair, result arrived at (-2104.0, 2688.2, 1.2); 0 fall events on 654.
- ship 2 02:54:42Z: from (-2202.6, 2582.7, 18.6) to 36396's hold spawn (-2223.4, 2572.2, 1.4): hop link 4 kind walk,
  bot reached (-2223.4, 2572.2, 1.3).
- ship 2 toward 36399 (-2197.3, 2595, 1.8), which lies under the raised deck: no hop. The direct path is INCOMPLETE
  (path_type 4) ending on the raised deck about 19 yd from the target vs the bot's 21.5 yd, so the `!stalled` gap
  gate (NAV_LINK_GAIN_YD 2) counts it as progress; `moveto` then reports arrived on 2D distance at z 20.1.

Files: `acceptance.check` (+ `acceptance-result.txt`), `events.sh` (+ `events.txt`).
