"""two.py: the fights that take more damage with the Totemcaller as a plain creature: who fights, who is struck when, who dies when, harm of each"""
import worth,sys; from worth import *
TBb=tab(G['rgb']); TBq=tab(G['qzb'])
NAME={245143:'Totemcaller',245146:'Warbringer',245139:'Mystic',245145:'Beasttamer',245190:'Saberfang',241911:'Rumbler',241869:'Avatar',241872:'241872',241874:'241874',241876:'241876'}
def trace(al,aT,fT,p,until,eff=.7,dt=.5):
    al=dict(al); t=0; held=None; o=[]; d=[]; H=C.Counter()
    while al and t<min(until,300):
        n=len(al); big=min(n,14); ar=look(aT,big); fo=look(fT,big)
        if n>=3: held=pick2(al,held,p)
        elif held not in al: held=min(al)
        if not o or o[-1][1]!=held: o.append((t,held))
        for g in list(al):
            e,l,f=al[g]; H[e]+=harm(e)*dt; l-=ar*dt+fo*(1-eff)*dt/n+(fo*eff*dt if g==held else 0)
            if l<=0: d.append((t,NAME.get(e,e),round(l/1e6,1))); del al[g]
            else: al[g]=(e,l,f)
        t+=dt
    return o,d,H,t
for t,TB,k,t0 in(('rgb',TBb,'rgbc',2423),('rgb',TBb,'rgbd',2406),('qzb',TBq,'qzbd',2255),('qzb',TBq,'qzbc',2281),('rgb',TBb,'rgba',2241)):
    CURVE[0]=TB
    for s,nx,al in starts(k):
        if round(s)!=t0: continue
        print('==',k,t0,'next arrival in',round(nx-s) if nx<1e8 else '-', [(NAME.get(v[0],v[0]),round(v[1]/1e6,1),'%.0f%%'%(100*v[1]/v[2]),'harm %.3f'%harm(v[0])) for v in sorted(al.values())])
        sd=S[k]; print('   as played: deaths',sorted((round(sd.kill[g]-s,1),NAME.get(v[0],v[0])) for g,v in al.items()))
        for nm,p in(RULES[0],RULES[2]):
            o,d,H,T=trace(al,*TB,p,nx-s); print('  ',nm,'secs',T,'harm %.2f'%sum(H.values()),{NAME.get(a,a):round(b,2) for a,b in H.items()}); print('      struck',[(a,NAME.get(al[g][0],al[g][0]),) for a,g in o]); print('      deaths',d)
