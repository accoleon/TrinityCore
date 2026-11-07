# Item 618 - parked-bot step-aside separates a stacked pair in one step

Slice slice-i618, build `run.build = 44c78a5deddb` (run_id 2). A = Halsey (guid 9), B = Fanley (guid 10),
both `.bots mode <bot> staged` and `.bots goal <bot> none`. `Bot.EventLog.Level = 1`, `Bot.Spacing.Unstack = 1`.

## Trial 1 - same spot
`bots teleport Halsey|Fanley -11128.0 561.6 80.6 0` (identical coordinates; centre distance 0).
After the step: `Bot 'Halsey' is online at (-11128.0, 561.6, 80.6)`, `Bot 'Fanley' is online at (-11127.3, 560.2, 80.7)`
-> hypot = 1.565 yd.

## Trial 2 - 0.28 yd apart
Before: `Bot 'Halsey' is online at (-11128.0, 561.6, 80.6)`, `Bot 'Fanley' is online at (-11127.8, 561.8, 80.6)` -> hypot 0.283.
After 8 s and again after 60 s more: Halsey (-11128.0, 561.6, 80.6), Fanley (-11127.3, 560.2, 80.7) -> hypot 1.565 yd (>= 1.5, > 1.2).

## Event store (all step_aside rows in run 2, read after the 60 s soak)
```
402|10|start||0
420|10|end|1|0
1447|10|start||0.25017091631889343
1466|10|end|1|0.25017091631889343
```
Payloads: 1447 `{"phase":"start","other_entry":0,"other_guid":"Player-1-00000009","apart_yd":0.25017091631889343}`,
1466 `{"phase":"end",...,"apart_yd":0.25017091631889343,"n":1}`. The vplan query (end rows with n >= 3) = 0.
