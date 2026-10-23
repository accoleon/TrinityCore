# item 826 - every bot walk steers within an 80 yd horizon

Slice `slice-i826`, pool inactive (`Bot.AutoLogin.Min = Max = 0`); the bots run are the ones logged in by
name: Furybot (7) and Heldin (160) staged at their slice-i844 start points with `.bots teleport` (offline
record) / `.bots guide stage Heldin 0`, plus Amelia, Andra, Everard, Hadrian, Nolen, Morlune on their own
guides. Runs 11 (`ceacea4693ab`, about 18 min) and 12 (`7d08428e7834`, about 8 min; adds `dst_shortcut` to
`Travel.steer.fall`). Queries: `acceptance.sh <bots-events.sqlite> 11`; output: `acceptance-output.txt`.

## Results (runs 11-12)

1. dest_tile targets: Heldin run 11 (5 legs to (-10.62, -837.84)); Furybot run 12 (5 legs to
   (-504.58, -1938.69); its fall at the staged start also reports `dst_shortcut = dest_tile`).
2. Legs 305, shortcut legs (`path_type & 24`) 0.
3. Longest leg 80.0 yd (2D).
4. Heldin's staged hop: `hop_done` 25 332 ms / 5 legs / 386.0 yd path (run 11 trip 1), 51 294 ms / 5 legs
   (run 11 trip 7, re-staged), 46 526 ms / 4 legs (run 12). Furybot's staged hop: **no hop_done** - see below.
5. Legs per caller: quest 216 (80 far), router 89 (69 far). Blocked: Furybot at (-512.0, -1953.1, 1260.7)
   map 2444 (15 events), Hadrian at (-6217.5, -3771.7, 244.1) map 0 (10), Morlune at (3804.1, 909.7, -7.3)
   map 1 (10).

## Furybot

The i844 start (-804.07, -2004.98, 1603.74) hangs 306 yd above the ground (1297.4): a bot has no client to
apply gravity, so it never fell, and every bearing from there is NOPATH. `BotSteer` now lets such a bot
fall first (`Travel.steer.fall`, drop 306.4), then it walks 5 legs (path types 196/4/1/1/4). The hop's
target (z 1291.4) is on a ledge 30 yd above where the navmesh path ends (-512.0, -1953.1, 1260.7): the
direct path is `10` (NOPATH|SHORTCUT). Builds `657c4c5`/`0e774e2`, which did not path-check a target
inside the horizon, "arrived" in 85 944 / 85 392 ms only through a final 2-point 34.7 yd leg of type 10
up that ledge - the straight line this item removes. With the check the hop ends `hop_failed` (watchdog,
126 s) in all three attempts.

## Heldin

On `0e774e2` Heldin's last leg went to the guide point at z 812.7, 25 yd under the ground (type 145,
2 points); the bot ended inside the terrain and every later bearing failed. The direct-leg check walks it
to the ground z under the point instead (838.1) and the next step's trip arrives (14 317 ms).
