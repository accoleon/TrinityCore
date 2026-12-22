"""wipes.py RUN - each fight with three deaths and more before The Hoardmonger: creatures alive at its start of the end, what was joined when, what killed"""
import sys; from lib import *
for s,p in load(sys.argv[1]).items():
    G=grid(p,p['end']); d=[(t,k,x.get('killer_name')) for t,k,K,x in p['rows'] if K=='death.died' and t<(p['end'] or 1e9)]; i=0
    while i<len(d):
        g=[x for x in d[i:] if x[0]<=d[i][0]+60]; i+=len(g)
        if len(g)<3: continue
        a=g[0][0]; J=[(round(t-a),x['result'],x.get('creatures'),x.get('beside'),round(x.get('proj_kill_s') or 0),round(x.get('healer_mana_pct') or 0)) for t,k,K,x in p['rows'] if K=='pull.leftover' and x['result'] in('overlap','joined','walk_on') and a-70<t<a]
        ev=C.Counter(p['entry'][u] for u in G['A'][int(a)]); last=C.Counter()
        for t,k,u,h,kd,sp in p['taken']:
            if a-6<t<=a and k==g[0][1]: last[(p['entry'][u],sp or 'melee')]+=h
        print(s,p['level'],round(a),[x[1][:4]+f'+{x[0]-a:.0f}' for x in g],'alive',[len(G['A'][int(a)-q]) for q in(40,30,20,10,0)],dict(ev),'| joins',J,'| first:',last.most_common(3))
