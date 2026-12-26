"""lows.py FILE.sqlite... [--below PCT]: every fall of a member (no tank) below PCT of its maximum health between the key's start and The Hoardmonger, both sides: what took
the health in the 6 s before the lowest point by source ability, yards to the healer, and (ours) what the healer cast in those seconds."""
from dives import *
P=.35
if '--below' in sys.argv: i=sys.argv.index('--below');P=float(sys.argv[i+1])/100;del sys.argv[i:i+2]
_n={}
def nm(K,i):
    if i==0: return 'melee'
    if K['names'].get(i): return K['names'][i]
    if i not in _n:
        import subprocess,re
        o=subprocess.run([R+'dev-tools/wowdb2/bin/wowdb2','get','SpellName','--id',str(i)],capture_output=True,text=True).stdout;m=re.search(r'^Name\s+(.+)$',o,re.M);_n[i]=m.group(1).strip() if m else str(i)
    return _n[i]
def falls(K):
    out=[]
    for g,(nme,sp,ro) in K['members'].items():
        if ro=='tank': continue
        v=sorted([(p[0],p[3]/p[4]) for p in K['pos'].get(g,()) if p[4] and p[0]<=K['end']]+[(x[0],x[8]/x[9]) for x in K['taken'] if x[1]==g and x[9] and x[8] is not None and x[5] and x[0]<=K['end']]);cur=None
        dead=[t for t,q in K['dead'] if q==g]
        for t,h in v:
            if any(d-.05<=t<=d+60 for d in dead) and h==0 and not(cur and t-cur[0]<3): continue
            if h<P:
                if cur and t-cur[2]<6: cur[2]=t;cur[:2]=(t,h) if h<cur[1] else cur[:2]
                else: cur=[t,h,t];out.append((g,cur))
    return [(g,c[0],c[1],any(abs(c[0]-d)<3 for d in dead)) for g,c in out]
if __name__=='__main__':
    sets=[('logs +20 to +22',[K for K in map(log,[r for r in RUNS if r not in('22759760','27702609')]) if 20<=K['level']<=22]),('logs +23 to +25',[K for K in map(log,[r for r in RUNS if r not in('22759760','27702609')]) if K['level']>=23])]
    for f in sys.argv[1:]: sets.append((pathlib.Path(f).stem,keys(f)))
    for n,L in sets:
        F=[(K,)+x for K in L for x in falls(K)];by=C.Counter();sh=C.Counter();det=[]
        for K,g,t,h,dead in F:
            tk=[x for x in K['taken'] if x[1]==g and t-6<=x[0]<=t+.1];s=C.Counter()
            for x in tk: s[(nm(K,x[4]) if x[4] else 'melee '+str(x[3]))]+=x[5]
            tot=sum(s.values()) or 1;top=s.most_common(1)[0][0] if s else '?';by[top]+=1
            for k,v in s.items(): sh[k]+=v/tot
            he=next(q for q in K['members'] if K['members'][q][2]=='healer');p,o=near(K,g,t),near(K,he,t);yd=f"{((p[1]-o[1])**2+(p[2]-o[2])**2)**.5:.0f}" if p and o else '?'
            det.append((h,f"   {K['label']} {K['route']} {t:.0f} s {SP.get(K['members'][g][1],K['members'][g][1])} {h:.0%}{' DEAD' if dead else ''}, healer {yd} yd: "+', '.join(f'{k} {v/tot:.0%}' for k,v in s.most_common(3))+(' | healer: '+', '.join(f"{e[0]-t:.1f} {nm(K,int(str(e[4].get('spell')).split()[0]))}>{e[4].get('target')}" for e in K['ev'] if e[1]==he and e[2]=='rotation' and (e[3]=='cast_verified' or e[3] in('blow_heal','aftercare') and e[4].get('what')=='cast') and e[4].get('spell') and t-6<=e[0]<=t)[:260] if 'ev' in K else '')))
        print(f"{n}: parties {len(L)}, falls below {P:.0%} a party {len(F)/len(L):.2f}, deaths {sum(x[4] for x in F)}; largest part: "+', '.join(f'{k} {v/len(L):.2f}' for k,v in by.most_common(7)))
        if '-v' not in sys.argv: open(os.environ.get('VF_OUT','/dev/null'),'a').write(n+'\n'+'\n'.join(x[1] for x in sorted(det))+'\n')
