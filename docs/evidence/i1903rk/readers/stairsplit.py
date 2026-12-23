"""stairsplit.py SIDES.pkl TAG: from the Sentinel's last blow to Nalorakk's first, fights (a creature engaged) and the gaps between them: seconds, the party's damage a second (M), creatures alive (mean),
damage by entry (M), kills; SIDES: load.py of slice i1903qz, slib: its lib.py."""
import sys; sys.path.insert(0,'/tmp/rk'); import slib, collections as C
S=slib.load(sys.argv[1]); tag=sys.argv[2]
for k in ['22980036','26968381']+[tag+a for a in ('aa','ab','ac','ad','ba','bb','bc','bd')]:
    s=S[k]; b={x[0]:x[1:] for x in s.s['boss']}
    a=b[244100][1]; z=b[246404][0] if 246404 in b else a+500
    print('==',k,'Sentinel ends %.0f, Nalorakk begins +%.0f'%(a,z-a))
    seg=[];cur=None
    for i in range(int(a)+1,int(z)+1):
        al={g for g in s.alive.get(i,()) if s.ent[g] not in (244100,)}
        f=bool(al) and s.fight[i]
        if cur and cur[0]==f: cur[2]=i
        else: cur=[f,i,i]; seg.append(cur)
    # gaps of under 3 s belong to the fight
    out=[]
    for x in seg:
        if out and not x[0] and x[2]-x[1]<2: out[-1][2]=x[2]; continue
        if out and out[-1][0]==x[0]: out[-1][2]=x[2]
        else: out.append(list(x))
    for f,x,y in out:
        n=y-x+1
        if not f: print('   +%4.0f %4d s between'%(x-a,n)); continue
        d=C.Counter(); w=C.Counter()
        for t,sp,_,am,_,g,e,kl,_ in s.s['d']:
            if x<=t<y+1: d[e]+=am; w[sp]+=am
        al=[len(s.alive.get(i,())) for i in range(x,y+1)]
        kl=C.Counter(s.ent[g] for g,t in s.kill.items() if x<=t<=y+1.5)
        print('   +%4.0f %4d s fight | %.2f M/s | alive %.1f | %s | by %s | kills %s'%(x-a,n,sum(d.values())/n/1e6,sum(al)/n,' '.join('%d:%.0f'%(e,v/1e6) for e,v in d.most_common(7)),' '.join('%s:%.2f'%(q[:4],v/n/1e6) for q,v in w.most_common()),dict(kl)))
