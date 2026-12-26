"""Creatures that entered a gather that did not name them: first contact, who, where, the member nearest to it and the tank. joined.py DB..."""
import sys,math,collections as C;from sides import *
N=C.Counter();K=C.Counter()
for d in sys.argv[1:]:
    for S in keys(d):
        pass
        K[S['route']]+=1
        for t,g,f,ty,p in S['ev']:
            if (f,ty)==('pull','engaged') and not p.get('in_pack') and p.get('entry') in(241869,241911,241872,241874,241876,250478,241868,241870,241871):
                N[S['route'],p['spawn_id'],p['name']]+=1
                def at(v,t):
                    c=[x for x in v if abs(x[0]-t)<=1.5];return min(c,key=lambda x:abs(x[0]-t)) if c else None
                ds=sorted((round(math.dist(q[1:3],(p['x'],p['y']))),S['members'][m][0][:5]+'/'+S['members'][m][2]) for m in S['members'] if (q:=at(S['pos'].get(m,[]),t)))
                ch=[e[4].get('chain') for e in S['ev'] if e[2]=='pull' and e[3]=='chain' and t-20<=e[0]<=t][-1:]
                print(f"{S['label']} {S['route'][-8:]} {t:7.1f} {p['name'][:16]} {p['spawn_id']} on {p.get('victim')} at ({p['x']:.0f},{p['y']:.0f}) near {ds} chain {ch}")
for q,n in N.most_common(): print(q,n,'of',K[q[0]])
