# i992-hammer-of-wrath raw windows

Archive: `stacks/evidence-archive-2026-11-13/docs/evidence/i992-hammer-of-wrath/`

| file | md5 | what |
|---|---|---|
| Server.log | 480a5a0bbfe5cd6910f612baf7058ee0 | boot 2 (timestamped appender, flags 19): five wings windows 16:05:59-16:08:22 UTC |
| Bots.log | f94d6c1580e299d63bcc24f9645b5765 | boot 2 bot lines: `Retglory cast 20271 -> 24275`, plain Judgment casts |
| Server.boot1.log | f968fa68d7e9942e90383f78729e8934 | boot 1 (no timestamps): one window, lines 15898-15931, 24275 casts at 35.5% and 26.7% |
| Bots.boot1.log | 6abbb5563bc1e68a7bdf89d367afb067 | boot 1 bot lines |
| acceptance-check.out.log | 0f4d5f1e3eecbdda220927ff67f72387 | `observe slice-i992 check --since-boot acceptance.check`: 13 passed, 0 failed |

Windows (boot 2, Server.log, UTC; applied -> removed, Hammer of Wrath 24275 casts):
1. 16:05:59 -> 16:06:11, none
2. 16:06:30 -> 16:06:42, none
3. 16:07:08 -> 16:07:20, 16:07:18 hp 17.1%
4. 16:07:39 -> 16:07:51, none
5. 16:08:10 -> 16:08:22, 16:08:12 hp 79.3%, 16:08:21 hp 4.4%

Plain Judgment rotation casts (Bots.log `rotation cast verified: spell 20271`): 16:07:23, 16:07:28, 16:07:33, 16:08:00, 16:08:05, 16:08:23, all outside the windows.
