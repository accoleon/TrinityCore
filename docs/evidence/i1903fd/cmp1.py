from norm import *
import sys
def active(ts,gap=6): ts=sorted(ts); return sum(b-a for a,b in zip(ts,ts[1:]) if b-a<gap)
R=[ref(c) for c,_ in REFS]
O={s:load([s]) for s in('dd','df','dg','dn','dj')}
def agg(L,name):
    c=collections.Counter(); per=collections.defaultdict(list); act=0; src=collections.defaultdict(lambda:collections.Counter())
    for r in L:
        ts=[h['t'] for h in r['hits']]; act+=active(ts)
        for h in r['hits']:
            if h['sp']==0:
                c['swing']+=1; c[h['out']]+=1; s=src[h['src']]; s['n']+=1; s[h['out']]+=1
                if h['net']>0: per[h['src']].append(h['net'])
            c['net0' if h['sp']==0 else 'net1']+=h['net']; c['stag']+=h['stag']; c['ci']+=h['ci']
        for t,a,*_ in r['ticks']: c['tick']+=a
        for t,w,sp,raw,eff,_ in r['heals']: c['h_'+w]+=eff; c['r_'+w]+=raw
        for t,sp in r['casts']: c[('c',sp)]+=1
    m=act/60; tot=c['net0']+c['net1']
    print(f"{name:14s} active {m:6.1f} min | swings/s {c['swing']/act:.2f} dodge {100*c['dodge']/c['swing']:.1f} parry {100*c['parry']/c['swing']:.1f} miss {100*c['miss']/c['swing']:.1f} | net M/min melee {c['net0']/m/1e6:.1f} spell {c['net1']/m/1e6:.1f} | staggered {100*c['stag']/tot:.0f}% ticks {c['tick']/m/1e6:.1f} CI {100*c['ci']/tot:.1f}% | heal eff M/min own {c['h_own']/m/1e6:.1f} other {sum(v for k,v in c.items() if isinstance(k,str) and k.startswith('h_') and k!='h_own')/m/1e6:.2f} raw own {c['r_own']/m/1e6:.1f} other {sum(v for k,v in c.items() if isinstance(k,str) and k.startswith('r_') and k!='r_own')/m/1e6:.2f} | /min "+' '.join(f"{n} {c[('c',s)]/m:.2f}" for n,s in(('PB',119582),('CI',1241059),('FB',115203),('BoB',115399),('Niu',132578),('KS',121253),('TP',100780),('BoK',205523),('EH',322101))))
    return per,src
pr={}
for r,(c,n) in zip(R,REFS): pr[n]=agg([r],n)
po={s:agg(O[s],s) for s in O}
names=[k for k,v in sorted(pr['+24 reference'][1].items(),key=lambda x:-x[1]['n'])][:16]
print('landed swing after armor etc, before absorbs, median k / landed share')
for n in names:
    print(f'{n:26s}',*(f"{st.median(p[0][n])/1e3:6.0f}/{100*len(p[0][n])/p[1][n]['n']:3.0f}" if p[0].get(n) else '     -    ' for p in list(pr.values())+list(po.values())))
