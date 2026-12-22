"""A run's enemies after The Hoardmonger in first-hit order: entry, first own position, the nearest spawn (one to one, corrected spawn table), forces; gathered into pulls at gaps of more than GAP s without a new enemy.
Usage: route24.py CREATURE.tsv UNITS.json KEY[,KEY] [gap]"""
import sys,json,math,io,contextlib
K=sys.argv[3]; gap=float(sys.argv[4]) if len(sys.argv)>4 else 12
with contextlib.redirect_stdout(io.StringIO()):
    import mdt
runs=json.load(open(sys.argv[2]))
W={e:mdt.forces[e] for e in mdt.forces}
for r in runs:
    if str(r['key']) not in K.split(',') or not r['hits']: continue
    us=[u for u in r['units'].values() if W.get(u['id'],0)>0 and u['pos']]
    pr=[]
    for a,u in enumerate(us):
        for s in mdt.spawns[u['id']]: pr.append((math.dist(u['pos'],s['xy']),a,s['guid']))
    pr.sort();ua,ug,m=set(),set(),{}
    for d,a,g in pr:
        if a in ua or g in ug or d>45: continue
        ua.add(a);ug.add(g);m[a]=(g,d)
    boss=next((u['first'] for u in r['units'].values() if u['id']==241812),0)
    L=sorted((u['first'],a) for a,u in enumerate(us))
    tot=0;last=None
    print('== +%d %s Hoardmonger pull %.0f, duration %.0f'%(r['key'],r['code'],boss,r['duration']))
    seen=0
    for t,a in L:
        u=us[a];tot+=W[u['id']]
        g=m.get(a)
        if u['pos'][1]<-5290 or (u['pos'][0]>4600) or t>boss:
            if last is not None and t-last>gap: print('   ---- pull at %.0f (forces so far %d)'%(t,tot-W[u['id']]))
            print('   %6.1f-%6.1f %-24s %s -> %s %s  %d'%(t,u['last'],u['name'],u['pos'],g[0] if g else 'none',round(g[1],1) if g else '',tot))
        last=t
