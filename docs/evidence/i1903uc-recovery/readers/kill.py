#!/usr/bin/env python3
"""Kills the Rogue of each party of the second half twice by the server's `bots hurt`: once ten seconds into Loa Speaker Nanea's fight and once ten
seconds after her death. Ends once every party had both, or after SECONDS.
usage: kill.py SLICE EVENTS.SQLITE SECONDS"""
import sqlite3, subprocess, sys, time

BOSS = 244889
slice_name, path, limit = sys.argv[1], sys.argv[2], float(sys.argv[3])
done = {}
end = time.time() + limit
while time.time() < end and len(done) < 14:
    time.sleep(2)
    db = sqlite3.connect("file:%s?mode=ro" % path, uri=True, timeout=20)
    rows = db.execute(
        "select k.instance_id, m.name, c.begin_ms, c.end_ms from creature_combat c join unit u on u.id = c.unit "
        "join keystone_run k on k.instance_id = c.instance_id and k.run_id = c.run_id join keystone_member m on m.keystone_run = k.id "
        "where u.entry = ? and m.name like 'Mireldaf%' and k.run_id = (select max(run_id) from run) order by c.begin_ms", (BOSS,)).fetchall()
    now = time.time() * 1000
    db.close()
    for instance, name, begin, over in rows:
        for step, due in (("fight", begin + 10000), ("after", over + 10000 if over else None)):
            if due is None or now < due or (name, step) in done or (step == "fight" and over):
                continue
            answer = subprocess.run(["tools/observe/observe", slice_name, "console", "bots hurt %s 100 10" % name], capture_output=True, text=True)
            done[(name, step)] = now
            print(int(now), name, step, answer.stdout.strip()[-120:].replace("\n", " "), flush=True)
print("done", len(done))
