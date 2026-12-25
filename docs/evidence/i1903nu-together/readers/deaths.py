"""Deaths before 260 s: key, second, spec, the victim's damage of the last 6 s by spell in % of its maximum health (health taken; absorbed apart),
whether every member was dead at once before 260 s, members that got up since the death before; for each the healer's distance to victim and tank
8, 4 and 0 s before, the healer's casts of those 8 s, the victim's own defensives and externals ready as it fell.
python3 deaths.py <archive> <run>"""
import sys,collections,math
from common import *
SPEC={62:'Arcane',65:'Holy Paladin',66:'Protection',71:'Arms',104:'Guardian',250:'Blood',255:'Survival',257:'Holy Priest',258:'Shadow',261:'Subtlety',262:'Elemental',263:'Enhancement',264:'Restoration Shaman',266:'Demonology',268:'Brewmaster'}
c=open_db(sys.argv[1]); run=int(sys.argv[2]); total=logged=blood=0; table=[]; detail=[]; wipes=[]
UN={i:n for i,n in c.execute('select id,name from unit')}
for n,inst,s,rt,M in keys(c,run):
    S=samples(c,run,M,s,s+260000); F=falls(c,run,s,M,260)
    h=[g for g in M if 'heal' in M[g][2]][0]; tank=[g for g in M if M[g][2]=='tank'][0]
    alive={g:True for g in M}; wipe=None
    for t,g,a in sorted((r[0],g,r[4]) for g in M for r in S[g]):
        alive[g]=a
        if not any(alive.values()) and wipe is None: wipe=(t-s)/1000
    if wipe is not None: wipes.append((rt,n,round(wipe,1)))
    total+=len(F)
    if rt=='blood': blood+=len(F)
    else: logged+=len(F)
    prev=None
    for ft,g,ready in F:
        L=c.execute('select spell,health_removed,absorbed,max_hp,source from damage_taken where run_id=? and guid=? and t between ? and ?',(run,g,ft-6000,ft)).fetchall()
        mx=max([r[3] or 1 for r in L] or [1]); by=collections.Counter(); ab=0
        for sp,hr,a,_,src in L: by[(sp,UN.get(src,'?'))]+=100*(hr or 0)/mx; ab+=100*(a or 0)/mx
        up=0
        if prev:
            for m in M:
                v=[r[4] for r in S[m] if prev<=r[0]<=ft]; up+=sum(1 for x,y in zip(v,v[1:]) if y and not x)
        sec=(ft-s)/1000
        table.append(f"{rt:13s} {n} {sec:6.1f} {SPEC.get(M[g][1],M[g][1]):18s} | "+'; '.join(f"{spell(k[0])} ({k[1]}) {v:.0f}" for k,v in by.most_common(5) if v>=1)+f" | absorbed {ab:.0f} | got up since the death before {up}")
        d=[]
        for back in (8,4,0):
            P,V,T=(at(S[x],ft-back*1000) for x in (h,g,tank))
            d.append('-%d s: victim %s tank %s%s'%(back,'%2.0f yd'%math.dist(P[1:3],V[1:3]) if P and V else '?','%2.0f yd'%math.dist(P[1:3],T[1:3]) if P and T else '?','' if P and P[4] else ' (healer dead)'))
        casts=[]
        for t,p in c.execute("select t,payload from event_row where run_id=? and guid=? and feature='rotation' and type in ('cast_verified','cast_unverified') and t between ? and ? order by t",(run,h,ft-8000,ft)):
            p=json.loads(p); tg=p.get('target',''); casts.append(f"{(t-ft)/1000:.1f} {spell(p['spell'])}>"+('victim' if tg==M[g][0] else 'self' if tg==M[h][0] else tg or '-'))
        own=ready.get('own',[]); ext=ready.get('externals',[])
        rd=[spell(x[0]) for x in own if x[1]==0 and not x[2]]; up_=[spell(x[0]) for x in own if x[2]]
        ex=[f"{spell(x[1])} ({M[x[0]][0] if x[0] in M else x[0]})" for x in ext if x[2]==0]
        detail.append(f"{rt:13s} {n} {sec:6.1f} {SPEC.get(M[g][1])}{' (the healer)' if g==h else ''}\n    healer: "+' | '.join(d)+f"\n    cast: "+(', '.join(casts) or 'nothing')+
            f"\n    own ready: {', '.join(rd) or 'none'}; standing: {', '.join(up_) or 'none'}; on cooldown: {len([x for x in own if x[1]>0 and not x[2]])}; externals ready: {', '.join(ex) or 'none'}")
        prev=ft
print(f"deaths before 260 s: {total} | logged routes {logged} | blood {blood}")
print('keys with every member dead at once:',wipes or 'none')
per=collections.Counter()
for n,inst,s,rt,M in keys(c,run): per[(rt,n)]=len(falls(c,run,s,M,260))
print('by key:',' '.join(f"{r}/{k}={v}" for (r,k),v in per.items()))
print('\n'.join(table)); print('\n## healer, casts, defensives'); print('\n'.join(detail))
