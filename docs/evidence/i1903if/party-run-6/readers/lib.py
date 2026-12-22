"""load(DB, RUN): per party (keystone `running` rows) the members' rows, seconds from the key's start."""
import sqlite3, json, collections as C, math, statistics as st
SP = {'Viad':'Brew','Kuko':'Resto','Tufl':'Feral','Tret':'Arms','Saed':'Outlaw'}
SKIP_F = "('facing','target','steer','executor','spacing','follow','lead','owner','heal','startup')"
def connect(db): return sqlite3.connect(f"file:{db}?mode=ro", uri=True, timeout=60)
def keys(c, R):
    n = dict(c.execute("select guid,name from bot")); K = {}
    for t, g, p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t", (R,)):
        d = json.loads(p)
        if d['result'] == 'running' and g in n: K.setdefault(n[g][-2:], (t, d['level'], d['instance_id']))
    return n, K
def parties(db, R, only=None, extra=()):
    c = connect(db); n, K = keys(c, R)
    for s in sorted(K):
        if only and s not in only: continue
        t0, lv, inst = K[s]
        M = {g: SP[x[:4]] for g, x in n.items() if x[-2:] == s and x[:4] in SP}; q = ','.join(map(str, M))
        ev = []
        for t, g, f, ty, p, x, y in c.execute(f"select t,guid,feature,type,payload,x,y from event where run_id=? and guid in ({q}) and t>=? and (feature not in {SKIP_F} or (feature='owner' and type='claim') or (feature='spacing' and type='posture' and payload like '%ground_walk%') or (feature='heal' and type in ('done','projection'))) order by t,id", (R, t0)):
            ev.append(((t - t0) / 1000, g, f + '.' + ty, p, x, y))
        wipes = []; comp = None
        for t, g, k, p, x, y in ev:
            if k == 'wipe.wipe' and '"detected"' in p and (not wipes or t - wipes[-1] > 5): wipes.append(t)
            if k == 'run.keystone_complete' and comp is None: comp = t
        last = max(e[0] for e in ev)
        end = min(v for v in (comp, wipes[2] + 15 if len(wipes) > 2 else None, 2500, last) if v is not None)
        enc = [(nm, (o - t0) / 1000, ((z - t0) / 1000) if z else end, r, i) for nm, o, z, r, i in c.execute("select name,opened_ms,ended_ms,result,id from encounter where run_id=? and instance_id=? and opened_ms>=? order by opened_ms", (R, inst, t0))]
        yield dict(s=s, t0=t0, lv=lv, inst=inst, M=M, n=n, ev=[e for e in ev if e[0] <= end], end=end, wipes=[w for w in wipes if w <= end], enc=[e for e in enc if e[1] <= end])
def J(p): return json.loads(p)
def med(v, f='{:.1f}'):
    v = [x for x in v if x is not None]
    return '-' if not v else f.format(st.median(v))
def rng(v, f='{:.0f}'):
    v = [x for x in v if x is not None]
    return '-' if not v else f"{f.format(st.median(v))} ({f.format(min(v))}-{f.format(max(v))})"
