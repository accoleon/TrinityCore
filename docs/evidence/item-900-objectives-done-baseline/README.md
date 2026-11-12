# Guide.quest.objectives_done baseline (slice-900)

Binary `048c3927f410` (run 2 of the slice event store); run 1 is the slice's first boot on the template
binary `6eff60a82dd1` (before the fix). Bot B = Halsey (guid 9), Westfall route. Store:
`logs/worldserver/bots-events.sqlite` of slice-900.

## Steps (rows: id | type | payload)

1. `bots quest Halsey add 187` -> no `objective`/`objectives_done` row for 187 before the sweep's
   `303 | given_up` (the route-sweep `Bot.Questing.AbandonUnwantedQuests` abandons it every 10 s).
2. `bots quest Halsey add 187`, 1 s, `bots quest Halsey complete 187`:
   - `443 | objective | {"quest":187,"objective":254908,"objective_type":0,"object":1085,"from":0,"to":5,"required":5}`
   - `444 | objectives_done | {"quest":187}`
   - `463 | given_up` (sweep) - one `objectives_done` for this stay on the log.
   Each later add/complete cycle (551/552, 667/668) is again objective then objectives_done.
3. 187 staged COMPLETE, `bots logout Halsey`: `character_queststatus` guid 9 = `187 1`.
   `bots login Halsey` at t=1794510363943, 30 s soak:
   - `708 | given_up | {"quest":187,... "5 credited objective(s)" ...}` (first tick: the observer runs before
     the sweep in the same tick, so 187 was on the log COMPLETE when first seen)
   - `objectives_done` rows for guid 9 with t >= login: **0**
4. `bots quest Halsey add 26393`, 12 s: only `876 | given_up | {"quest":26393,... "1 credited objective(s)"}`;
   `objective` and `objectives_done` rows for 26393: **0**.
5. `objectives_done` rows with no earlier `objective` row for the same bot, quest and run:
   run 1 (pre-fix binary): **3** (ids 11 guid 44 quest 12657, 18 guid 9 quest 26288, 25 guid 10 quest 26288 -
   boot rows for quests already complete); run 2 (fix): **0**. vplan step 2 query on the slice file: `0`;
   vplan step 3: `5`; vplan step 1 on the slice characters DB: `3`.
6. `bots quest Halsey remove 187` / `remove 26393` -> `status 0 (none)`.

Raw store and row dump: see `RAW-WINDOWS.md`.
