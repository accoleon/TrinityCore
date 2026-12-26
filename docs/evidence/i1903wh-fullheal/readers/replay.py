"""replay.py NAME=FILE.sqlite...: the uses a full-heal rule adds. A member (tank apart) at PCT or less that lost its health over the last LOST ms at a rate that empties it within DEAD ms, the heal ready (193 s recovery less 15 s for
each armament faded on the healer and 3 s a paid Holy Power spender), no Forbearance, within 40 yd. A use the rule adds takes the heal from the next real one when that comes before the recovery."""
import sys,bisect,collections as C
from ours_loh import load,at
LOST=3000
def go(f,rules):
    c,K=load(f); O={r:[0,0,0,[]] for r in rules}
    for k in K:
        z=k['z']; red=[(t,15) for t, in c.execute("select t from member_aura where guid=? and spell in(432502,432496) and what=2",(k['h'],))]
        red+=[(x*200,3) for x in {t//200 for t, in c.execute("select t from damage_done where guid=? and spell in(415091,53600)",(k['h'],))}|{t//200 for t, in c.execute("select t from heal_done where guid=? and spell in(85673,85222,156322)",(k['h'],))}]; red.sort()
        hits=C.defaultdict(list)
        for t,g,l,m in c.execute("select t,guid,health_removed,max_hp from damage_taken where instance_id=? and health_removed>0 and max_hp>0",(k['i'],)): hits[g].append((t,100*l/m))
        for r in rules:
            pct,dead,combat=r; uses=list(k['loh']); new=[]
            ev=[]
            for g in k['M']:
                if k['M'][g][1]=='tank': continue
                for t,p in ((t,at(k['hp'][g],t)) for t in range(int(z),int(k['e']),250)):
                    if 0<p[1]<=pct: ev.append((t,g,p))
            ev.sort(key=lambda e:e[0])
            for t,g,p in ev:
                lost=sum(l for u,l in hits[g] if t-LOST<u<=t)
                if lost<=0 or p[1]/lost*LOST>dead: continue
                l=[u for u,*_ in uses if u<=t]+[u for u,_ in new if u<=t]; last=max(l) if l else -1e15
                if (t-last)/1000+sum(q for u,q in red if last<u<=t)<193: continue
                if any(w==g and 0<=t-u<30000 for u,w in k['forb']+new): continue
                h=at(k['hp'][k['h']],t)
                if h[1]<=0 or ((h[2]-p[2])**2+(h[3]-p[3])**2)**.5>40: continue
                if any(w==g and 0<=u-t<400 for u,w,*_ in uses): continue
                new.append((t,g)); d=[x for x in k['dead'] if x[1]==g and 0<x[0]-t<4000]; nxt=[u for u,*_ in uses if u>t]
                O[r][0]+=1; O[r][1]+=bool(d); O[r][2]+=bool(nxt and (nxt[0]-t)/1000+sum(q for u,q in red if t<u<=nxt[0])<193)
                O[r][3].append(f"{k['name']} {(t-z)/1000:.1f} {k['M'][g][2]} {p[1]:.0f}% lost {lost:.0f}{' DEATH' if d else ''}{' self' if g==k['h'] else ''}")
    for r,v in O.items(): print(f"  at {r[0]} % or less, empty within {r[1]} ms: added {v[0]} ({v[0]/len(K):.2f} a key), before a death {v[1]}, takes it from a later real use {v[2]} |",'; '.join(v[3][:12]))
if __name__=='__main__':
    for a in sys.argv[1:]:
        n,f=a.split('='); print(n); go(f,[(25,1200,1),(25,2000,1),(25,3000,1),(35,2000,1),(35,3000,1)])
