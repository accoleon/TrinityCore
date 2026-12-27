#!/usr/bin/env python3
"""behave.py A.sqlite B.sqlite [SECONDS] : what the two sets' creatures did, per key over the first SECONDS (250): mean per key, median, and a permutation test of the keys (two-sided)."""
import collections, random, sqlite3, statistics as st, sys
HI = int(sys.argv[3]) if len(sys.argv) > 3 else 250
def rows(p):
    db = sqlite3.connect(p); out = []
    tanks = {g for g, r in db.execute("select guid, role from keystone_member") if str(r).lower().startswith('t')}
    for inst, s in db.execute('select instance_id, started_ms from keystone_run order by party').fetchall():
        w = (inst, s, s + HI * 1000); one = lambda q, a=w: db.execute(q, a).fetchone()[0] or 0
        r = collections.OrderedDict()
        T = f"from damage_taken where instance_id=? and t between ? and ?"
        r['creature swings a minute'] = one(f"select count(*) {T} and kind='melee'") / HI * 60
        r['creature spell hits a minute'] = one(f"select count(*) {T} and kind='spell'") / HI * 60
        r['periodic ticks a minute'] = one(f"select count(*) {T} and kind='periodic'") / HI * 60
        r['damage taken by the tank (M)'] = sum(d or 0 for g, d in db.execute(f"select guid, damage {T}", w) if g in tanks) / 1e6
        r['damage taken by the others (M)'] = sum(d or 0 for g, d in db.execute(f"select guid, damage {T}", w) if g not in tanks) / 1e6
        r['damage done (M)'] = one("select sum(amount) from damage_done where instance_id=? and t between ? and ?") / 1e6
        r['deaths'] = one(f"select count(*) {T} and killed=1")
        c = db.execute("select begin_ms, end_ms, begin_x, begin_y, unit from creature_combat where instance_id=? and begin_ms between ? and ? order by 1", w).fetchall()
        r['creatures fought'] = len(c)
        r['first creature woken (s)'] = (c[0][0] - s) / 1000 if c else HI
        r['median second a creature is woken'] = st.median([(x[0] - s) / 1000 for x in c]) if c else HI
        r['median life of a creature (s)'] = st.median([(x[1] - x[0]) / 1000 for x in c if x[1]]) if c else 0
        how = collections.Counter(h for h, in db.execute("select w.how from creature_woken w join creature_combat c on c.id=w.combat where c.instance_id=? and c.begin_ms between ? and ?", w))
        r['woken by notice'] = how['notice']; r['woken by assistance'] = how['assist']
        out.append(r)
    return out
A, B = rows(sys.argv[1]), rows(sys.argv[2]); R = random.Random(1)
print(f'{len(A)} and {len(B)} keys, first {HI} s\n{"":<36}{"base":>10}{"candidate":>11}{"median":>10}{"median":>10}{"p":>8}')
for k in A[0]:
    a, b = [r[k] for r in A], [r[k] for r in B]; o = abs(st.mean(a) - st.mean(b)); P = a + b; c = 0
    for _ in range(5000):
        R.shuffle(P); c += abs(st.mean(P[:len(a)]) - st.mean(P[len(a):])) >= o - 1e-12
    print(f'{k:<36}{st.mean(a):10.2f}{st.mean(b):11.2f}{st.median(a):10.2f}{st.median(b):10.2f}{c/5000:8.3f}')
