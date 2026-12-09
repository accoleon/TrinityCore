# i1644 raw windows

Archived under `stacks/evidence-archive-2026-12-08/docs/evidence/i1644/`:

| file | md5 | what |
|---|---|---|
| `resdebug-server-log-lines.log` | 3c01e4504b3627d79703026c71270031 | the scratch `RESDEBUG` lines of each slice Server.log run: `Server.log.2026-12-09_03-29-43` is the unfixed build (decline in the teleport window, then the delayed resurrection with no request data, then SIGSEGV); `Server.log.2026-12-09_03-35-03` and `Server.log` are the fixed build (decline, timeout, second accept, cleared request, revive-then-die) |
| `coredump-325710-info.log` | 9160674892d8bfe5518b2cf0f2a2a55c | `coredumpctl info 325710`: the unfixed build's SIGSEGV, frame #0 worldserver+0x1d44a1b, inside `Player::ResurrectUsingRequestDataImpl()` (symbol at 0x1d44950) |
