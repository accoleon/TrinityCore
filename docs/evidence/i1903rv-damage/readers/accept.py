# the acceptance to second 620: per key the damage on creatures, fight seconds (party damage over 0.2 M), seconds out of combat, damage a fight second and a clock second, by specialization; deaths
from mix import *; import statistics as S, sys
RV=sys.argv[1]
def key(ev):
    D=C.defaultdict(C.Counter)
    for t,s,a,*_ in ev:
        if 0<=t<W: D[int(t)][s]+=a
    act=[x for x in D if sum(D[x].values())>2e5]; q=C.Counter()
    for x in act: q.update(D[x])
    return len(act),q
def deaths(P): return [t for t,in P.d.execute("select t from event_row where run_id=? and instance_id=? and feature='death' and type='died' and t between ? and ?",(P.run,P.inst,P.st,P.st+W*1000))]
for route,ps in (('blood',[J+'qt.sqlite',J+'rh.sqlite','/tmp/rv/rm.sqlite',RV]),('log-23320902',[J+'qx.sqlite','/tmp/rv/rm.sqlite',RV]),('log-24460440',[J+'qx.sqlite','/tmp/rv/rm.sqlite',RV]),('log-24953478',[J+'qx.sqlite','/tmp/rv/rm.sqlite',RV])):
    n,q=key(refev(route)); lt=sum(q.values())
    print(f'\n## {route}: log {lt/1e6:.0f} M in {n} fight s, {lt/n/1e6:.2f} M a fight s,',{k[:9]:round(v/n/1e6,3) for k,v in q.items()})
    for p in ps:
        A=[]
        for P in ours(p,route):
            m,o=key(ourev(P,W)); A.append((sum(o.values()),m,o,len(deaths(P)),P.lv))
        for lab,B in (('all',A),('no wipe',[a for a in A if a[3]<4])):
            if not B or (lab=='no wipe' and len(B)==len(A)): continue
            sp={k[:9]:round(S.mean(a[2][k]/a[1] for a in B)/1e6,3) for k in B[0][2]}
            print('%-10s +%d %-7s keys %d  M %.0f  fight s %.0f  out s %.0f  M/fight s %.2f (log %.2f)  M of the log %.2f  deaths %s'%(p.split('/')[-1][:-7],B[0][4],lab,len(B),S.mean(a[0] for a in B)/1e6,S.mean(a[1] for a in B),W-S.mean(a[1] for a in B),S.mean(a[0]/a[1] for a in B)/1e6,S.mean(a[0]/a[1] for a in B)/(lt/n),S.mean(a[0] for a in B)/lt,[a[3] for a in B]),sp)
