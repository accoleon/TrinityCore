import sqlite3, re, sys, json, subprocess, math
# usage: casts.py <sqlite> <serverlog-lines-file> [window_before_s]
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
lines = open(sys.argv[2]).read().splitlines()
win = float(sys.argv[3]) if len(sys.argv) > 3 else 6.0
BOSS = {'Vexhul': (691.6, -16.2), 'Ithraz': (691.3, 15.9)}
enc = {r[1]: (r[0], r[2]) for r in db.execute("select id,instance_id,opened_ms from encounter where encounter_id=3421")}
names = {r[1]: r[0] for r in db.execute("select guid,name from bot")}
for l in lines:
    m = re.search(r"\[3421 t=([\d.]+)s i(\d+)\] (\w+) \(\d+\) casts \d+ (Clotted Bolt|Concentrated Spittle) on (\w+)", l)
    if not m: continue
    t, inst, boss, sp, victim = float(m[1]), int(m[2]), m[3], m[4], m[5]
    if inst not in enc: continue
    eid, opened = enc[inst]
    at = opened + int(t * 1000)
    g = names.get(victim)
    print(f"== pull {eid} (i{inst}) t={t}s {boss} {sp} on {victim}")
    if g is None: continue
    rows = db.execute("select t,subsystem,feature,type,x,y,payload from event where guid=? and t between ? and ? and ((feature in ('encounter','owner','pull','knockback','spacing') and type not in ('posture','party_sight','front_detour','step_aside')) or (feature='rotation' and type='cast' and (payload like '%\"spell\":355,%' or payload like '%\"spell\":6795,%' or payload like '%\"spell\":62124,%'))) order by t", (g, at - int(win*1000), at + 1500)).fetchall()
    bx, by = BOSS[boss]
    for r in rows:
        d = math.hypot(r[4]-bx, r[5]-by) if r[4] is not None else -1
        print(f"   {(r[0]-opened)/1000:7.1f} d={d:5.1f} {r[2]}/{r[3]} {r[6][:170]}")
