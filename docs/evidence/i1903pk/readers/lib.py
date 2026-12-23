"""Hazard escapes of the recorded keys: bot tracks, picks, episodes. Read only.

A pick is one hazard walk order (`Travel.steer.leg` caller hazard) to a spot more than 1.5 yd from the episode's last one.
An episode is a stint of the movement owner `hazard` (claim to release).
"""
import sqlite3, json, bisect, math, collections, os, pickle
DB = os.environ.get('DB', '/home/accoleon/.claude-personal/jobs/25936b7b/tmp/no.sqlite')
CACHE = os.environ.get('CACHE', '/tmp/i1903pk-cache.pkl')
PARTIES = {i: list(range(95 + 5 * i, 100 + 5 * i)) for i in range(8)}
KEY = ['aa20', 'ab20', 'ac20', 'ad20', 'ba24', 'bb24', 'bc24', 'bd24']
ROLE = ['tank', 'healer', 'arms', 'ele', 'sub']        # guid order: Kedrel, Braev, Gelvein, Gouglor, Tethou
MELEE = {'tank', 'healer', 'arms', 'sub'}
MELEE_DD = {'arms', 'sub'}
def party(g): return (g - 95) // 5
def role(g): return ROLE[(g - 95) % 5]

def load():
    if os.path.exists(CACHE):
        return pickle.load(open(CACHE, 'rb'))
    db = sqlite3.connect(f'file:{DB}?mode=ro&immutable=1', uri=True)
    D = {}
    tr = collections.defaultdict(list)
    for t, g, x, y in db.execute("select t,guid,x,y from event where run_id=3 and map=2825 and x is not null and guid between 95 and 134 order by t"):
        v = tr[g]
        if not v or v[-1][0] != t: v.append((t, x, y))
    D['track'] = dict(tr)
    def rows(sub, feat, typ=None):
        s = "select t,guid,type,payload,x,y from event where run_id=3 and map=2825 and subsystem=? and feature=?"
        a = [sub, feat]
        if typ: s += " and type=?"; a.append(typ)
        return [(t, g, ty, json.loads(p), x, y) for t, g, ty, p, x, y in db.execute(s + " order by t,id", a)]
    D['hazard'] = rows('Combat', 'avoid', 'hazard')
    D['owner'] = [r for r in rows('Movement', 'owner')]
    D['legs'] = [(t, g, d['caller'], d['dst_x'], d['dst_y']) for t, g, ty, d, x, y in rows('Travel', 'steer', 'leg')]
    D['white'] = [(t, g, d['hand'], d['outcome']) for t, g, ty, d, x, y in rows('Combat', 'damage', 'white')]
    D['done'] = [(t, g, d['spell'], d['amount'], d.get('target_guid'), d.get('target_entry')) for t, g, ty, d, x, y in rows('Combat', 'damage', 'done')]
    D['taken'] = rows('Combat', 'damage', 'taken')
    D['posture'] = rows('Combat', 'spacing', 'posture')
    D['sight'] = rows('Combat', 'spacing', 'party_sight')
    D['death'] = rows('Combat', 'death', 'died')
    D['stand'] = rows('Group', 'pull', 'stand_pack')
    D['cast'] = rows('Combat', 'rotation')
    D['healcast'] = rows('Combat', 'heal', 'cast')
    D['keystone'] = rows('Group', 'run')
    D['fight_end'] = rows('Combat', 'rotation', 'fight_end')
    D['enc'] = db.execute("select instance_id,name,opened_ms,ended_ms,result from encounter where run_id=3 order by opened_ms").fetchall()
    pickle.dump(D, open(CACHE, 'wb'))
    return D

class Track:
    def __init__(self, v): self.v = v; self.t = [r[0] for r in v]
    def at(self, t, tol=1500):
        i = bisect.bisect_left(self.t, t)
        if i < len(self.t) and self.t[i] == t: return self.v[i][1:]
        a = self.v[i - 1] if i else None
        b = self.v[i] if i < len(self.v) else None
        if a and b and b[0] - a[0] <= 3000:
            f = (t - a[0]) / (b[0] - a[0]); return (a[1] + f * (b[1] - a[1]), a[2] + f * (b[2] - a[2]))
        c = a if a and t - a[0] <= tol else b if b and b[0] - t <= tol else None
        return c[1:] if c else None

def hyp(a, b): return math.hypot(a[0] - b[0], a[1] - b[1])

def fights(D):
    """Per party the in-combat stretches: damage done by the party with gaps under 5 s."""
    out = collections.defaultdict(list)
    for r in D['done']:
        if not r[5] or not 95 <= r[1] <= 134: continue
        v = out[party(r[1])]
        if v and r[0] - v[-1][1] <= 5000: v[-1][1] = r[0]
        else: v.append([r[0], r[0]])
    return out

def episodes(D):
    """[(guid, start, end, [picks])], pick = dict(t, spot, haz) with haz the hazard named by the last pick row before it."""
    haz = collections.defaultdict(list); legs = collections.defaultdict(list); own = collections.defaultdict(list)
    for t, g, ty, d, x, y in D['hazard']: haz[g].append((t, d))
    for t, g, c, x, y in D['legs']:
        if c == 'hazard': legs[g].append((t, x, y))
    for t, g, ty, d, x, y in D['owner']:
        if d.get('owner') == 'hazard': own[g].append((t, ty))
    eps = []
    for g in own:
        if not 95 <= g <= 134: continue
        start = None
        for t, ty in own[g]:
            if ty == 'claim' and start is None: start = t
            elif ty == 'release' and start is not None:
                eps.append([g, start, t, []]); start = None
    eps.sort(key=lambda e: (e[0], e[1]))
    for e in eps:
        g, a, b, p = e
        H = haz[g]; ht = [h[0] for h in H]
        L = legs[g]; lt = [l[0] for l in L]
        last = None
        for t, x, y in L[bisect.bisect_left(lt, a):bisect.bisect_right(lt, b)]:
            if last and math.hypot(x - last[0], y - last[1]) <= 1.5: continue
            i = bisect.bisect_right(ht, t) - 1
            while i >= 0 and H[i][1]['what'] not in ('ground', 'front_arc', 'least_bad'): i -= 1
            h = H[i] if i >= 0 and t - H[i][0] < 15000 else None
            p.append(dict(t=t, g=g, spot=(x, y), haz=h[1] if h else {}, ht=h[0] if h else None))
            last = (x, y)
    return eps
