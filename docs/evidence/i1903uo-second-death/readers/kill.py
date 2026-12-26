#!/usr/bin/env python3
"""Stages the deaths of the wave with the server's `bots kill`, one thread a party, on the half-second member samples of the live archive.
Suffix o.: the Rogue 30 s into Loa Speaker Nanea's fight, and again as soon as it lives. Suffix p.: the Warrior 12 s into the party's first fight, again 5 s
after its raise; once that fight is over and everybody lives, the Rogue is put 72 yd back on the tank's own walk and killed there, 60 yd
behind the party at least.
usage: kill.py SLICE EVENTS.SQLITE SECONDS [SUFFIX]"""
import math, sqlite3, subprocess, sys, threading, time

BOSS, POLL = 244889, 0.4
slice_name, path, limit = sys.argv[1], sys.argv[2], float(sys.argv[3])
only = sys.argv[4] if len(sys.argv) > 4 else None
end = time.time() + limit
lock = threading.Lock()


def query(db, sql, *args):
    for _ in range(20):
        try:
            return db.execute(sql, args).fetchall()
        except sqlite3.OperationalError:
            time.sleep(0.2)
    return []


def say(name, step, answer):
    with lock:
        print(int(time.time() * 1000), name, step, answer, flush=True)


def console(line):
    out = subprocess.run(["tools/observe/observe", slice_name, "console", line], capture_output=True, text=True)
    return (out.stdout + out.stderr).strip().replace("\n", " ")[-160:]


def party(run, instance, guids, suffix):
    db = sqlite3.connect("file:%s?mode=ro" % path, uri=True, timeout=20)
    names = {g: n for g, n, _ in guids}
    who = lambda head: next(g for g, n in names.items() if n.startswith(head))
    tank, rogue, warrior = who("Morvik"), who("Mireld"), who("Menvar")

    def state(guid):
        rows = query(db, "select t, x/100.0, y/100.0, z/100.0, flags from member_sample where guid=? and run_id=? order by t desc limit 1", guid, run)
        return rows[0] if rows else None

    def until(test):
        while time.time() < end:
            value = test()
            if value:
                return value
            time.sleep(POLL)
        return None

    alive = lambda g: (lambda s: s and s[4] & 1)(state(g))
    fights = lambda: any((s := state(g)) and s[4] & 1 and s[4] & 4 for g in names)

    def kill(guid, step):
        for _ in range(4):
            answer = console("bots kill " + names[guid])
            say(names[guid], step, answer)
            if "dead" in answer and "already" not in answer:
                return until(lambda: not alive(guid))
            time.sleep(1)

    if suffix[0] == "o":
        begun = until(lambda: query(db, "select min(c.begin_ms) from creature_combat c join unit u on u.id=c.unit where u.entry=? and c.instance_id=? and c.run_id=?", BOSS, instance, run)[0][0])
        if begun and until(lambda: time.time() * 1000 >= begun + 30000) and kill(rogue, "fight"):
            if until(lambda: alive(rogue)):
                kill(rogue, "again")
        return
    if not until(fights):
        return
    time.sleep(12)
    if not kill(warrior, "fight") or not until(lambda: alive(warrior)):
        return
    time.sleep(5)
    if not kill(warrior, "again"):
        return
    calm = [0.0]

    def over():
        if fights() or not all(alive(g) for g in names):
            calm[0] = 0.0
            return False
        calm[0] = calm[0] or time.time()
        return time.time() - calm[0] >= 2.0

    if not until(over):
        return
    trail = query(db, "select x/100.0, y/100.0, z/100.0 from member_sample where guid=? and run_id=? order by t desc limit 600", tank, run)
    spot = next((p for p in trail if math.dist(p[:2], trail[0][:2]) >= 72), None)
    if not spot:
        say(names[rogue], "behind", "no place 72 yd back on the tank's walk")
        return
    say(names[rogue], "back", console("bots teleport %s %.2f %.2f %.2f" % (names[rogue], *spot)))
    time.sleep(0.2)     # the teleport lands on the next tick; the member then runs for its party
    kill(rogue, "behind")


threads, seen = [], set()
while time.time() < end and len(seen) < (1 if only else 14):
    db = sqlite3.connect("file:%s?mode=ro" % path, uri=True, timeout=20)
    for key, run, instance in query(db, "select id, run_id, instance_id from keystone_run where run_id=(select max(run_id) from run)"):
        rows = query(db, "select guid, name, role from keystone_member where keystone_run=?", key)
        if key in seen or len(rows) < 5 or (only and not rows[0][1].endswith(only)):
            continue
        seen.add(key)
        threads.append(threading.Thread(target=party, args=(run, instance, rows, rows[0][1][-2:])))
        threads[-1].start()
    db.close()
    time.sleep(1)
for thread in threads:
    thread.join()
say("-", "done", "parties %d" % len(seen))
