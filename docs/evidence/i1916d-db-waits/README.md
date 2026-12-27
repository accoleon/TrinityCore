# Database waits on the servers' threads (i1916d-db-waits)

Base `9e8e54bc3c0f`, candidate: the commits of `slice/i1916d` after it.

## Why one write took 4.8 s

The statement was `REPLACE INTO bot_stopped` of one bot (a single row by its primary key, no other writer of that row), sent by
`BotQuestMgr::FailStep` on the synchronous connection from the map 2444 thread. It was not a wait for a free connection:
`GetFreeConnection` spins, and the map thread used 3 ms of processor time.

The archive has no record of its MySQL. The base play here has one (`readers/dbwatch.py`, once a second), and the same wait came by
itself at 17:54:00 to 17:54:09: every connection that committed stood in `waiting for handler commit`, up to 3.8 s, **with no lock wait and
no transaction that held one**. The host recording shows the same picture for both (`tables/host-*.txt`): the dirty pages climb to 400-580 MB
within seconds and fall in the second the commits return, while the pressure on disk stays at 7 % or less. So the statement waits
inside InnoDB's commit, for the write of its log to the file system (btrfs, mounted with `commit=120`). That the file system's own transaction
commit is what holds it is an inference from the dirty pages; no kernel stack was taken. It is not a 5 s job, a lock or a wait limit.

Any autocommit write on a map or world thread is exposed to it, so the fix is to have none there.

## The change

`BotDb` (`BotDb.h/.cpp`, `BotDbQueue.h`): the bot framework's statements run in the order given on one thread of their own. `BotMgr::Shutdown`
finishes the queue before the database closes. Memory is the authority for stops, goals, cursors, rotations and the roster; the rows are for the
next boot. Login reads, the route, death and level histories and the periodic roster reload go through the same queue and are taken when ready;
account names, finder seats, the enabled bots' cursor routes and three creature indexes are read at startup. Console commands still read directly.

## Results

Plays: `play.stage`, 78 open-world bots and 7 parties, ten minutes, 8 map threads, one play a build. Base 9e8e54bc3c0f, candidate ab374304cb8b.
The final commit e14367d642b3 changes only the console path of `.bots guide stage`; it had the lock test and the offline checks, **no play**.
Host load at the start of the play: base 47, candidate 21.

| | base | candidate |
|---|--:|--:|
| synchronous bot database calls in the play, without route loads | 711 | 35 (the stage file's own, `BotStageMgr.cpp`) |
| longest of them | 4.9 ms | 0.3 ms |
| longest first load of a guide route on a map thread | 26.4 ms | 7.4 ms |
| stall rows in the play caused by the database | 0 | 0 |
| row locks held 5 s while idle bots stop (`tables/*-locktest*.txt`) | map 0 and the world waited 3.1 s | final commit: no stall row, 3 bots stopped inside the lock, rows written at the release |
| cursors resumed after stop and start at the stored guide step | 36 of 38 | 37 of 39 (the same two bots differ) |
| stop, problem mark, goal and level rows changed by the stop | 0 | 0 |

- The row lock at second 420 of the plays met no synchronous write in either: the bots meant to stop then had stopped at once at second 345.
  On the base it held all four asynchronous workers, so every queued character save waited too; on the candidate only the bots' own thread.
- `tables/cand-locktest.txt` is ab374304cb8b: the console command waited 3.1 s behind the queue. e14367d642b3 corrects that.
- All stalls left in both plays (14 and 12 rows, 204 ms at most) are the slowest map, mostly threads queued for a processor.

## Not proved

- **Quests within chance of the base.** 305 quests turned in against 277, quest experience 403,860 against 265,995; levels 95 and 95; deaths 23 and 28.
  By bot the chance of such a difference is 0.04 (quests) and 0.01 (experience), by group of bots that share a spot 0.06 and 0.06
  (`tables/pairs.md`). No cause in the change was found, and none was excluded. It needs a second play of each build.
- **Finder seats.** The key parties hold none, and a party staged with `finder 3051` left no `bot_lfg_seat_restore` row at the stop.
- The candidate play is not of the final commit.
- The first load of a guide route still reads on the map thread (`route_load`).
- The base's 4.8 s wait is matched with the 17:54 commit waits by its shape; its own MySQL was not recorded.
