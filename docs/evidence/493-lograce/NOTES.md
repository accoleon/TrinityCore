# Item 493 - AppenderFile log-rotation race (SIGSEGV at 0x74)

## Finding

`AppenderFile::_write` was unsynchronized: thread A could take the `exceedMaxSize` branch and call
`OpenFile(_fileName, "w", true)` -> `CloseFile()` (`fclose` + `logfile = nullptr`) while thread B was
still inside `fwrite`/`fflush` on the same `FILE*`. Synchronous `SQL(p)` logging (Log.AsyncEnable
unset) writes from DB worker threads and map threads concurrently, so with `Appender.SqlDetail` +
`Appender.DBErrors` set to `w` and a small max size the window is hit on nearly every rotation.
Offset `0x74` is inside glibc's `FILE` struct; the kernel signature is
`segfault at 74 ... error 4 in libc.so.6[86b4d,...]`.

## Fix

`src/common/Logging/AppenderFile.{h,cpp}`: add `std::mutex _writeMutex` to `AppenderFile` and hold a
`std::lock_guard<std::mutex>` for the whole body of `_write` (covers the rotation, the dynamic-name
path and the `fwrite`/`fflush`). Minimal, upstream style.

Commit: `d8b645078e4f598210d25122feffa0f3730e2f50`

## Stress-test configuration (slice config only, never committed)

`stacks/active/lograce493/configs/worldserver.conf`:

```
Appender.DBErrors=2,5,0,/logs/DBErrors.log,w,65536      (was ...10485760)
Appender.SqlDetail=2,2,0,/logs/SqlDetail.log,w,65536    (was ...10485760)
Logger.sql.sql=2,DBErrors SqlDetail
```

`--bots 20`, small max size so SqlDetail rotates every few seconds.

## Baseline (unfixed build, slice as created)

Command:

```
docker inspect -f '{{.RestartCount}} {{.State.StartedAt}}' wow-lograce493-worldserver
journalctl -k --since "<start>" | grep -c 'segfault at 74'
ls logs/worldserver/SqlDetail.log.* | wc -l
```

| metric | value |
|---|---|
| duration | 600 s |
| SqlDetail.log.* backups | 8 -> 83 (**75 new**) |
| `segfault at 74` since start | **10** |
| RestartCount | 0 -> 8 |
| StartedAt at end | 2026-10-13T22:11:07.933132941Z |

Verbatim kernel lines (tail):

```
Oct 13 15:02:09 cachyos-north kernel: worldserver[655115]: segfault at 74 ip 00007f1b168bab4d sp 00007f1b108f7be0 error 4 in libc.so.6[86b4d,7f1b1685c000+165000] likely on CPU 13 (core 13, socket 0)
Oct 13 15:02:39 cachyos-north kernel: worldserver[656922]: segfault at 74 ip 00007fc562de4b4d sp 00007fc55c6d2d00 error 4
Oct 13 15:02:39 cachyos-north kernel: worldserver[656920]: segfault at 74 ip 00007fc562de4b4d sp 00007fc55d6d4d00 error 4
Oct 13 15:02:59 cachyos-north kernel: worldserver[657220]: segfault at 74 ip 00007f078dd7fb4d sp 00007f07874f6d00 error 4 in libc.so.6[86b4d,7f078dd21000+165000] likely on CPU 29 (core 13, socket 0)
Oct 13 15:04:08 cachyos-north kernel: worldserver[657555]: segfault at 74 ip 00007f7cef5ecb4d sp 00007f7ce8ed2be0 error 4 in libc.so.6[86b4d,7f7cef58e000+165000] likely on CPU 8 (core 8, socket 0)
Oct 13 15:05:52 cachyos-north kernel: worldserver[658488]: segfault at 74 ip 00007f01a035eb4d sp 00007f0199af6be0 error 4 in libc.so.6[86b4d,7f01a0300000+165000] likely on CPU 10 (core 10, socket 0)
Oct 13 15:06:22 cachyos-north kernel: worldserver[659614]: segfault at 74 ip 00007ff44c8e7b4d sp 00007ffc8b3f7e20 error 4 in libc.so.6[86b4d,7ff44c889000+165000] likely on CPU 25 (core 9, socket 0)
Oct 13 15:07:32 cachyos-north kernel: worldserver[659951]: segfault at 74 ip 00007f1c43f5ab4d sp 00007f1c3d879be0 error 4 in libc.so.6[86b4d,7f1c43efc000+165000] likely on CPU 26 (core 10, socket 0)
Oct 13 15:11:18 cachyos-north kernel: worldserver[662949]: segfault at 74 ip 00007f4e70d69b4d sp 00007f4e6acf7d00 error 4 in libc.so.6[86b4d,7f4e70d0b000+165000] likely on CPU 30 (core 14, socket 0)
Oct 13 15:11:18 cachyos-north kernel: worldserver[662948]: segfault at 74 ip 00007f4e70d69b4d sp 00007f4e6b4f8d00 error 4
```

## Fixed (mutex build, `d8b645078e`, same 65536 max size)

Command: `./dev-loop.sh --stack lograce493` (deployed; container restarted by compose, RestartCount
reset to 0 at 2026-10-13T22:11:50Z).

| metric | value |
|---|---|
| duration | 1200 s |
| SqlDetail.log.* backups | 99 -> 321 (**222 new**) |
| `segfault at 74` since start | **0** |
| RestartCount | 0 (unchanged) |
| StartedAt at end | 2026-10-13T22:11:50.714063079Z |

Verbatim result:

```
FIXED start=2026-10-13 15:12:08 rc=0 backups=99
FIXED end dur=1200s rc=0 2026-10-13T22:11:50.714063079Z backups=321 newbackups=222 segv_since_start=0
--- any segfault lines:
(empty)
```

## Conclusion

Baseline crashed within 45 s of the run starting (10 segfaults, 8 restarts in 10 min at ~0.125
rotations/s). With the mutex, 222 rotations in 20 min produced zero 0x74 segfaults and the
RestartCount did not move. The 10-13 live crash times matching the SqlDetail.log rotation backups is
the same race, now closed.
