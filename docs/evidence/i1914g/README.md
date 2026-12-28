# Boards as structs, exact gate bits, shared helpers

- `perf-scopes-zbh-zbi.txt`: BotPerf time per bot update and per call, sets `i1903zbh` and `i1903zbi`. Nearly every scope rose 3-5 % a call, so the rows show host load and no single scope.
- `instructions-per-minute-zbh-zbi.txt`: instructions of each minute over the bot updates of that minute.
- `profile-zbh-zbi.txt`: share of the instruction samples per function, difference first; one minute of each set, with different fights.
- `unit-tests.txt`: the unit tests on the branch: two cases fail (`BotTargetOrders.cpp:191`, `CreatureNoMeleeFlags.cpp:138`). The branch changes neither the tests, the target planner nor SQL; the base was not run.

The effect of the changes on instructions is not measured.
