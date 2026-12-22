"""holds.py DB RUN: each wipe outside a boss fight: the seconds from its detection to the last corpse's release, the longest wait of one corpse for a clear revival point,
the nearest threat's distance from the point, the deaths within 15 s of a revival at the entrance, and the seconds from the wipe to the resume."""
import sqlite3, sys, json, collections, statistics as st
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); R = int(sys.argv[2]); n = dict(c.execute("select guid,name from bot")); K = {}; E = collections.defaultdict(list)
for t, g, f, ty, p in c.execute("""select t,guid,feature,type,payload from event where run_id=? and ((feature='run' and type='keystone') or (feature='death' and type in ('died','revived'))
   or (feature='recovery' and type in ('call','resume')) or (feature='wipe' and type='wipe')) order by t""", (R,)):
    if g not in n: continue
    s = n[g][-2:]; d = json.loads(p)
    if ty == 'keystone':
        if d.get('result') == 'running': K.setdefault(s, t)
    elif s in K: E[s].append((t, n[g], ty, d))
T = collections.defaultdict(list)
for s, v in sorted(E.items()):
    for i, (t, m, ty, d) in enumerate(v):
        if ty != 'wipe' or d.get('result') != 'detected' or d.get('encounter'): continue
        end = next((x[0] for x in v[i:] if x[2] == 'resume'), None); w = [x for x in v[i:] if end is None or x[0] <= end]
        hold = {}; longest = 0; yd = []; rel = t; up = {}; soon = 0
        for x, mm, q, dd in w:
            if q == 'call' and dd['call'] == 'wait_revival_clear': hold.setdefault(mm, x); yd.append(dd.get('revival_threat_yd', -1))
            elif q == 'call' and dd['call'] == 'release': longest = max(longest, x - hold.pop(mm, x)); rel = max(rel, x)
            elif q == 'revived':
                if mm in hold: longest = max(longest, x - hold.pop(mm))
                if dd.get('how') == 'dungeon_entrance': up[mm] = x
            elif q == 'died' and mm in up and x - up[mm] <= 15000: soon += 1
        r = ((end - t) / 1000 if end else None, longest / 1000, min(yd) if yd else -1, soon); T[s[0]].append(r)
        print(s, 'wipe at %.0f' % ((t - K[s]) / 1000), '; longest hold %.0f s' % r[1], '; threat at', '%.0f yd' % r[2] if yd else '-', '; dead again', soon, '; resumed after', '%.0f s' % r[0] if end else '-')
for l, x in T.items():
    a = [r[0] for r in x if r[0]]; h = [r[1] for r in x]
    print({'t': '+20', 'u': '+24'}[l], len(x), 'wipes outside a boss fight; wipe to resume median %.0f (%.0f-%.0f, n %d)' % (st.median(a), min(a), max(a), len(a)) if a else '', '; hold median %.0f, longest %.0f' % (st.median(h), max(h)), '; dead again within 15 s', sum(r[3] for r in x))
