"""run12-extra.py DB RUN: per party the first Nalorakk pull and kill, The Hoardmonger's pulls at +24 with each death's time into the pull, and the carry rounds that held."""
import sys, json, sqlite3, math, collections as C
db, R = sys.argv[1], int(sys.argv[2]); c = sqlite3.connect(f"file:{db}?mode=ro", uri=True); n = dict(c.execute('select guid,name from bot'))
MEM = ("Viad", "Kuko", "Tufl", "Tret", "Saed"); K = {}
for t, g, p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t", (R,)):
    d = json.loads(p)
    if d['result'] == 'running' and g in n: K.setdefault(n[g][-2:], (t, d['level'], d['instance_id']))
print("== completion and Nalorakk (s from the key's start; reference 26582959: Nalorakk pull 1422.9, kill 1645.9, limit 1920)")
for s, (t0, lv, ins) in sorted(K.items()):
    mem = {g: x[:-2] for g, x in n.items() if x[-2:] == s and x[:4] in MEM}; q = ','.join(map(str, mem))
    enc = c.execute("select name,opened_ms,ended_ms,result from encounter where run_id=? and instance_id=? and opened_ms>=? order by opened_ms", (R, ins, t0)).fetchall()
    comp = c.execute(f"select t,payload from event where run_id=? and guid in ({q}) and t>=? and feature='run' and type='keystone_complete' limit 1", (R, t0)).fetchone()
    nal = [(round((a - t0) / 1000), round((b - t0) / 1000) if b else None, r) for m, a, b, r in enc if m == 'Nalorakk']
    d = json.loads(comp[1]) if comp else {}
    print(s, '+%d' % lv, 'Nalorakk (pull, end, result)', nal, 'completed at %.0f s, elapsed %.0f s, in time %s, deaths %d' % ((comp[0] - t0) / 1000, d['elapsed_ms'] / 1000, d['in_time'], d['deaths']) if comp else 'not completed')
print("== The Hoardmonger at +24: deaths, s into the pull (spell of the last hit)")
for s, (t0, lv, ins) in sorted(K.items()):
    if lv != 24: continue
    q = ','.join(str(g) for g, x in n.items() if x[-2:] == s and x[:4] in MEM)
    for k, (a, b, r) in enumerate(c.execute("select opened_ms,ended_ms,result from encounter where run_id=? and instance_id=? and name='The Hoardmonger' and opened_ms>=? order by opened_ms", (R, ins, t0))):
        out = []
        for t, g, p in c.execute(f"select t,guid,payload from event where run_id=? and guid in ({q}) and feature='death' and type='died' and t between ? and ? order by t", (R, a, b + 5000)):
            h = c.execute("select payload from event where run_id=? and guid=? and feature='damage' and type='taken' and t between ? and ? order by t desc limit 1", (R, g, t - 3000, t + 1000)).fetchone()
            out.append('%.0f %s %s' % ((t - a) / 1000, n[g][:-2], json.loads(h[0]).get('spell') if h else '-'))
        print(s, 'pull', k + 1, r, 'length %.0f' % ((b - a) / 1000), '|', '; '.join(out) or 'no death')
print("== carry rounds that held (feature carry, type round, result hold): per party and place, rows, first and last s from the key's start, nearest spawn")
for s, (t0, lv, ins) in sorted(K.items()):
    q = ','.join(str(g) for g, x in n.items() if x[-2:] == s and x[:4] in MEM)
    A = {}
    for t, g, p, x, y, z in c.execute(f"select t,guid,payload,x,y,z from event where run_id=? and guid in ({q}) and t>=? and feature='carry' and type='round' order by t", (R, t0)):
        d = json.loads(p)
        if d.get('result') != 'hold': continue
        k = (round(x / 10) * 10, round(y / 10) * 10, d.get('nearest_spawn'), d.get('caller'))
        A.setdefault(k, []).append(((t - t0) / 1000, n[g][:-2], d.get('nearest_rim_yd')))
    print(s, '+%d' % lv, 'no hold' if not A else '')
    for (x, y, sp, who), v in sorted(A.items(), key=lambda kv: -len(kv[1])):
        print('   at (%d, %d) nearest spawn %s caller %s: rows %d, %.0f-%.0f s, members %s' % (x, y, sp, who, len(v), v[0][0], v[-1][0], ','.join(sorted({m for _, m, _ in v}))))
