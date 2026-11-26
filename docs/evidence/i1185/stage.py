"""Item 1185 staging: stage.py <slice> <events.sqlite> <t0 ms>. For every finder party, on its first
Group.pull 'pull' row naming a Spitebone Guardian (entry 47145), `.bots teleport` the party's casters
(priest, warlock, mage) to the west side of link 10 (-129.4 2176.6 114.1) and every other member to the link's far
end (-104.8 2168.37 105.16), map 33; one line per teleport to stdout. Exits when every party is staged."""
import sqlite3, subprocess, sys, time, json
slice_, db, t0 = sys.argv[1], sys.argv[2], int(sys.argv[3])
staged = set()
def con(line):
    return subprocess.run(['tools/observe/observe', slice_, 'console', line], capture_output=True, text=True).stdout.strip()
while len(staged) < 5:
    c = sqlite3.connect('file:' + db + '?mode=ro', uri=True)
    for t, g, p in c.execute("select t,guid,payload from event where feature='pull' and type='pull' and t>=? order by t", (t0,)):
        p = json.loads(p)
        if p.get('name') != 'Spitebone Guardian' or p['group'] in staged:
            continue
        grp = p['group']; staged.add(grp)
        mem = [r[0] for r in c.execute("select distinct guid from event where feature='run' and type='enter' and t>=? and json_extract(payload,'$.group')=? and guid is not null", (t0, grp))]
        for m in mem:
            n, cl = c.execute("select name,class from bot where guid=?", (m,)).fetchone()
            x, y, z = ((-129.4, 2176.6, 114.1) if cl in (5, 8, 9) else (-104.8, 2168.37, 105.16))
            print(f"+{(t-t0)/1000:.0f}s {grp} {n} class {cl} ->", con(f".bots teleport {n} {x} {y} {z} 33"), flush=True)
    c.close()
    time.sleep(1)
