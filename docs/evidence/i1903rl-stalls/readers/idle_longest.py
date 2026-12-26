"""The longest time of each key in which no creature fought the party: idle_longest.py DB RUN [UNTIL_S]"""
import sqlite3, sys


def longest_idle(con, run, instance, start_ms, until_s):
    end, at, best = start_ms + int(until_s * 1000), start_ms, (0, start_ms)
    for begin, stop in con.execute("select begin_ms, ifnull(end_ms, ?) from creature_combat where run_id=? and instance_id=? and begin_ms<? order by begin_ms",
                                   (end, run, instance, end)):
        best, at = max(best, (begin - at, at)), max(at, stop)
    seconds, since = max(best, (end - at, at))
    return seconds / 1000, (since - start_ms) / 1000


if __name__ == "__main__":
    con = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
    run = int(sys.argv[2])
    cap = float(sys.argv[3]) if len(sys.argv) > 3 else 1e9
    last = con.execute("select max(t) from event_row where run_id=?", (run,)).fetchone()[0]
    print("instance route until_s longest_s from_s")
    for inst, route, start, elapsed in con.execute("select instance_id, route, started_ms, case when result in ('in_time','over_time') then elapsed_ms end from keystone_run where run_id=? order by 1", (run,)).fetchall():
        until = min(cap, (last - start) / 1000, elapsed / 1000 if elapsed else 1e9)
        print(inst, route, round(until), *(round(x) for x in longest_idle(con, run, inst, start, until)))
