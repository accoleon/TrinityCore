# Members apart in the storm, and heals a hazard walk cancels

Den of Nalorakk +21, the ridge pack to the death of the Avatar of Determination, 28 parties of `log-22980036` at once (`set.stage`), `MapUpdate.Threads = 8` in the slice's `worldserver.conf`.
Two waves on two builds: a on b69a8d11695e, b on f631b6e5599 (the head). The check is judged by wave b. **Not met: 2 deaths, at most 1 allowed, and one of them is a member held apart from the healer in the storm.**

| | logs (18) | i1903vr, `log-22980036` only (12) | wave a (28) | wave b (28) |
|---|---|---|---|---|
| deaths / fights with one | 3 / 3 | 1 / 1 | 5 / 4 | 2 / 2 |
| non-tank members over 40 yd from the healer for over 3 s of a wind / winds | 8 / 76 | 8 / 145 (all 28 fights) | 5 / 107 | 1 / 102 |
| two and more heals cut within 2 s | - | 7 groups (all 28 fights) | 0 | 0 |
| tank sent late to a far shelter beside a nearer one | - | 7 of 101 (all 28 fights) | 10 of 84 | 3 of 89, none of them beside a shelter in 20 yd |
| Avatar's life, median s | 209 | 92 | 87 (p 0.50) | 92 (p 0.45) |
| pack, median s (`readers/pack.py`) | 97 | 157 | 132 (p 0.001) | 139 (p 0.011) |
| damage a second over the pack, median M | 3.76 | 1.83 | 1.67 (p 0.16) | 1.60 (p 0.040) |
| world tick, median / p95 / max ms | - | - | 1 / 23 / 284 | 14 / 37 / 224 |

p values: permutation of the means against the 12 fights of i1903vr. Deaths a fight, wave b against them: p 0.66 one-sided, so no change in deaths is shown in either direction.
Members apart, Fisher two-sided, wave b against: logs 0.005, i1903vr 0.085, i1903wh 0.034, wave a 0.21. The logs hold other groups and routes.
The damage a second over the pack is lower than i1903vr's while the pack is shorter; the cause is not looked for.

## Causes and changes

1. A strike (Pulverize) over the shelter the pair stands in ruled it out, and the far one was then kept: `BotShelterOrders` `SharedOf`. Now the strike counts as the time until it is over (`BotShelterPlan::ClearsInMs`, `SharedOption::ClearMs`). Found in wave a (vd, vh), only in wave b.
2. A held member's order changed to a shelter of its own: it keeps its order until it is free (`WaitsForRelease`).
3. The join rule counted absolute time in the wind, not what the longer walk adds: `JoinsParty`, also asked while the wind blows.
4. A member without a shelter stood in the whole wind: way back to the tank first, asked again every second. One that waits for a strike waits at its edge on the way (`WaitPlace`).
5. A member ahead of a tank that waits outside the winds' reach steps back over the edge (`StepsBack`; 9 and 14 orders).
6. A walk round creatures begun before the wind led the tank on through it: `BotWayOrders` gives way to the shelter (`LeadsPast`; 77 releases). Only in wave b.
7. An ordered raise stopped the healer on every escape leg, and the blow orders began a heal that holds it again each time: neither does so on a walk out (`BotAI::LeavesOnFoot`).
8. `PlanHealCrossing`: a low member out of the healer's range as well comes to the healer (logged members close the gap in 13 of 16). No row of the waves was looked for that shows it.

## Deaths

| wave | party, second | member | killed by | health over 8 s | yd healer / tank | what stood ready |
|---|---|---|---|---|---|---|
| b | vk 317.4 | Elemental | Pulverize 1240280 | 62 46 83 77 66 61 49 41 | 5 / 16 | held in a Glacial Tomb 10.1 s, free 0.4 s before the strike; Astral Shift pressed |
| b | vb 254.4 | Elemental | Harsh Winds 1252825 | 88 77 57 82 60 29 49 18 | 35 / 36 | held in a Glacial Tomb 7.6 s on its way to the party's shelter; Lay on Hands ready but parted by the ring's edge; health potion used |
| a | vd 311.4 | Elemental | Glacial Tomb 1241464 | 49 71 71 43 44 61 45 16 | 56 / 54 | cause 1; Lay on Hands on cooldown |
| a | vd 311.8 | Arms | Rumbling Ward 1296519 | 67 72 49 52 34 38 12 17 | 52 / 53 | cause 1 |
| a | vh 314.3 | Elemental | Rumbling Ward 1296519 | 52 35 69 54 45 30 22 7 | 59 / 58 | cause 1; Lay on Hands ready, out of reach |
| a | tm 392.3 | Arms | Glacial Tomb 1241464 | 67 67 40 40 9 56 24 28 | 35 / 60 | held 18 s while the tank led the pack on; every heal and Lay on Hands refused for line of sight |
| a | tc 532.6 | Arms | Rumbling Ward 1296519 | 77 100 71 73 44 48 36 25 | 5 / 11 | Lay on Hands on cooldown |

None of the dead had Forbearance. Server stalls of 1000 ms and more: wave a 3 (vm and vn second 39.1, vl 33.3; one moment, about 13:42:35), none before a death; wave b none.

## Not proved

- The two deaths of the key za are not played again; no healer died in the 56 fights, and i1903vr's 28 had none either.
- vb: why the healer did not cross to the held member. tm: no rule brings the healer back to a held member out of sight.
- Whole keys on this build.

`readers/` read `$RUNTIME_ROOT` copies of the archives; `tables/a-*` and `tables/b-*` are their output per wave, `RAW-WINDOWS.md` names the archives.
