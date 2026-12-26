import json,sys
"""joins grouped into events: same key, within 1.5 s and 25 yd"""
import math
for f in sys.argv[1:]:
    J=json.load(open(f)); G=[]
    for r in J:
        for g in G:
            if g[0]['key']==r['key'] and abs(g[-1]['t']-r['t'])<1.6 and any(math.dist((r['x'],r['y']),(q['x'],q['y']))<25 for q in g): g.append(r); break
        else: G.append([r])
    for g in G:
        r=g[0]; h=next((q['hit'] for q in g if q['hit']),None); ar=[(a[0],a[2],round(a[3])) for q in g for a in q['area']][:2]
        n=min((q['near'][0] for q in g if q['near']),default=None)
        print(f"{r['set']} k{r['key']} {r['route'][-8:]} {r['t']:.0f}s {'+'.join(q['name'].split()[-1]+str(q['spawn'])[-3:] for q in g)} ({r['x']},{r['y']}) tgt={r['target']} plan={[q['plan'] for q in g if q['plan']][:1]} hit={(h['dt'],h['spell'],h['src'],h['by']) if h else None} area={ar} near={n[0]}y {n[2]} s{n[3]} {n[4]} life={max(q['life'] or 0 for q in g)} {r['end']} d={len(r['deaths'])}")
