from lib import *
import pickle,os
W=620
BINS=[(0,0),(1,1),(2,3),(4,6),(7,10),(11,99)]
def b(n): return next(i for i,(a,c) in enumerate(BINS) if a<=n<=c)
def dec(ev):  # ev: list (t,spec,amount,target)
    T=C.defaultdict(set); D=C.defaultdict(C.Counter)
    for t,s,a,g in ev:
        if 0<=t<W: T[int(t)].add(g); D[int(t)][s]+=a
    secs=C.Counter(); dm=C.defaultdict(C.Counter)
    for x in range(W):
        n=len(T[x]|T.get(x-1,set())|T.get(x+1,set())) if x in T else 0
        k=b(n); secs[k]+=1; dm[k].update(D[x])
    return secs,dm
def refev(route):
    f=f'/tmp/rv/ref/{route}.pkl'
    if os.path.exists(f): return pickle.load(open(f,'rb'))
    r=ref(route); pl=r.players(); out=[]; ac,_=r.master()
    for a,l in mc.ref_player_damage(r,-10,2000).items():
        for t,sp,am,pet,cr,tg in l: out.append((t,pl[a]['spec'],am,tg+':'+str(ac[int(tg.split('.')[0])].get('gameID')),sp,pet,cr))
    pickle.dump(out,open(f,'wb')); return out
def ourev(P,W=2000):
    u=dict((a,(e,)) for a,e in P.d.execute('select id,entry from unit'))
    return [((t-P.st)/1000,mc.SPEC_NAMES.get(P.mem[g][0]),a or 0,f'{tg}:{u[tg][0]}',sp,(u[s][0] if s else 0),0) for t,g,sp,tg,a,s in P.d.execute('select t,guid,spell,target,amount,source from damage_done where run_id=? and instance_id=? and t>=? and t<?',(P.run,P.inst,P.st,P.st+W*1000)) if g in P.mem and u.get(tg,(0,))[0]]
if __name__=='__main__':
  for route,p in (('blood',J+'rh.sqlite'),('blood','/tmp/rv/rm.sqlite'),('blood',J+'qt.sqlite'),('log-23320902','/tmp/rv/rm.sqlite'),('log-24460440','/tmp/rv/rm.sqlite'),('log-24953478','/tmp/rv/rm.sqlite')):
    rs,rd=dec([e[:4] for e in refev(route)]); Ps=ours(p,route); S=C.Counter(); Dm=C.defaultdict(C.Counter)
    for P in Ps:
        s,d=dec([e[:4] for e in ourev(P,W)]); S.update(s)
        for k in d: Dm[k].update(d[k])
    n=len(Ps); specs=sorted({q for k in rd for q in rd[k]})
    print('\n##',route,p.split('/')[-1],'keys',n); tot=lambda d:sum(sum(v.values()) for v in d.values())
    print('damage M: log %.0f ours %.0f'%(tot(rd)/1e6,tot(Dm)/n/1e6))
    lr=0;ro=0
    for k,(a,c) in enumerate(BINS):
        r=sum(rd[k].values())/max(rs[k],1)/1e6; o=sum(Dm[k].values())/max(S[k],1)/1e6
        print(f'{a:>3}-{c:<3} sec log {rs[k]:4d} ours {S[k]/n:5.0f} | M/s log {r:5.2f} ours {o:5.2f} |', ' '.join('%s %.2f/%.2f'%(q[:9],Dm[k][q]/max(S[k],1)/1e6,rd[k][q]/max(rs[k],1)/1e6) for q in specs))
        lr+=o*rs[k]; ro+=r*S[k]/n
    print('our rates over the log seconds: %.0f M; log rates over our seconds: %.0f M'%(lr,ro))
