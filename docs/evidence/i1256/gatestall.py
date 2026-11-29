"""Item 1256: whether the melee gate stands behind a stall: gatestall.py <window.sqlite> <t0 ms> <stall-runN.txt>.
For every strict stall (stall.py's 'no damage, no heal' list: name, class, start s from the party's entry, length s) of a
member that wrote a Combat.spacing.posture what=melee row, the member's Group.pull.melee_gate rows from 30 s before the
stall to its end, and the last one's what (spot / step_out / stand)."""
import sqlite3, sys, ast, re
W, T0, ST = sys.argv[1], int(sys.argv[2]), sys.argv[3]
c = sqlite3.connect('file:' + W + '?mode=ro', uri=True)
one = lambda sql, *a: c.execute(sql, a).fetchone()[0]
group = None
tot = held = 0
for line in open(ST):
    m = re.match(r'== (Party-\S+)', line)
    if m:
        group = m.group(1)
        E = one("select min(t) from event where feature='run' and type='enter' and t>=? and json_extract(payload,'$.group')=?", T0, group)
        continue
    m = re.match(r'\s+stalls >15 s \(no damage, no heal\) \d+: (.*)$', line)
    if not m or group is None:
        continue
    for name, cls, start, dur in ast.literal_eval(m.group(1)):
        guid = one("select guid from bot where name=?", name)
        if not one("select count(*) from event where guid=? and t>=? and subsystem='Combat' and feature='spacing' and type='posture' and json_extract(payload,'$.what')='melee'", guid, T0):
            continue
        a, b = E + int((start - 30) * 1000), E + int((start + dur) * 1000)
        rows = c.execute("select json_extract(payload,'$.what'), json_extract(payload,'$.target'), json_extract(payload,'$.nearest_name') from event where guid=? and type='melee_gate' and t between ? and ? order by t", (guid, a, b)).fetchall()
        tot += 1
        held += bool(rows) and rows[-1][0] != 'spot'
        print(f"{group[-2:]} {name} class {cls} stall {start} s +{dur} s: gate rows {len(rows)}{', last ' + str(rows[-1]) if rows else ''}")
print(f"melee stalls {tot}; with a gate row whose last pick left the member out of melee reach (step_out/stand): {held}")
