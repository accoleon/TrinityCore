import re, sqlite3, json, math, sys
log, db, off = sys.argv[1], sys.argv[2], int(sys.argv[3])
run = int(sys.argv[4]) if len(sys.argv) > 4 else 8
con = sqlite3.connect(db)
names = {n: g for g, n in con.execute("select guid,name from bot")}
drop = {}; engage = {}; fury = {}
rows = []
for line in open(log, errors="replace"):
    m = re.search(r"\[(\d+)\] (i\d+) Nalorakk: engaged", line)
    if m: engage[m.group(2)] = int(m.group(1))
    m = re.search(r"\[(\d+)\] (i\d+) Nalorakk: Echoing Maul mark expires on (\w+) at \(([-\d.]+), ([-\d.]+)\).*(247301-[0-9A-F]+)", line)
    if m: drop[(m.group(2), m.group(6))] = (float(m.group(4)), float(m.group(5)), m.group(3))
    m = re.search(r"\[(\d+)\] (i\d+) Echo of Nalorakk Creature-0-1-2825-0-(247301-[0-9A-F]+): Spectral Slash 1255577 on (\w+)", line)
    if m: rows.append((int(m.group(1)), m.group(2), m.group(3), m.group(4)))
for ms, inst, echo, victim in rows:
    t = ms + off
    g = names.get(victim)
    ex, ey, carrier = drop.get((inst, echo), (None, None, "?"))
    pos = con.execute("select x,y,t from event where run_id=? and guid=? and x is not null and t<=? order by t desc limit 1", (run, g, t)).fetchone()
    d = math.hypot(pos[0]-ex, pos[1]-ey) if pos and ex is not None else -1
    ev = con.execute("select t, subsystem||'.'||feature||'.'||type, payload from event where run_id=? and guid=? and t between ? and ? and (feature in ('avoid','encounter') ) order by t desc limit 3", (run, g, t-4000, t)).fetchall()
    what = "; ".join("%+.1f %s %s" % ((e[0]-t)/1000, e[1].split('.',1)[1], (json.loads(e[2]).get('what','') + '/' + str(json.loads(e[2]).get('chosen', json.loads(e[2]).get('rule','')))) ) for e in ev)
    print("%s +%5.1fs %-13s echo %s by %-13s dist %5.1f | %s" % (inst, (ms-engage.get(inst,0))/1000, victim, echo[-3:], carrier, d, what[:230]))
