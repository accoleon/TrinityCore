"""Fortifying Brew in the three logged Brewmasters: maximum and current health at the cast and at the end, size of the same hit, Stagger's share."""
import sys; sys.path.insert(0,'/tmp/i1903fd')
from norm import *
for c,n in REFS:
    o=json.load(open(f'{S}ref-{c}.json')); r=ref(c); T=o['tank'][0]; t0=o['meta']['startTime']
    print(n,c); auras=collections.Counter(b for _,_,b in r['buffs']); print('  120954 rows',auras[120954],'115203 rows',auras[115203],'casts',sum(s==115203 for _,s in r['casts']))
    E=sorted([(h['t'],h['hp'],h['mx'],'hit') for h in r['hits'] if h['hp']]+[(t,a,b,'tick') for t,_,a,b in r['ticks'] if a])
    for t,k,s in r['buffs']:
        if s!=120954 or k not in('applybuff','removebuff'): continue
        b=[e for e in E if t-1.5<=e[0]<t-.001][-2:]; a=[e for e in E if t+.001<e[0]<=t+1.5][:2]
        if b and a: 
            x,y=b[-1],a[0]; h=sum(q[4] for q in r['heals'] if x[0]<q[0]<=y[0]); d=sum(z['net']-z['stag']-z['ci']-z['oabs'] for z in r['hits'] if x[0]<z['t']<=y[0])+sum(z[1] for z in r['ticks'] if x[0]<z[0]<=y[0])
            print(f"  {t:7.1f} {k:10s} before {x[1]/1e3:.0f}k/{x[2]/1e3:.0f}k {x[1]/x[2]:.2f}  after {y[1]/1e3:.0f}k/{y[2]/1e3:.0f}k {y[1]/y[2]:.2f} max x{y[2]/x[2]:.4f}  health change {(y[1]-x[1])/1e3:+.0f}k, less heals {h/1e3:.0f}k and damage {d/1e3:.0f}k = {(y[1]-x[1]-h+d)/1e3:+.0f}k, max change {(y[2]-x[2])/1e3:+.0f}k")
    G=collections.defaultdict(lambda:([],[])); ST=collections.defaultdict(lambda:([],[]))
    for h in r['hits']:
        if h['out']=='hit' and h['rawnet']>0 and h['un']:
            G[(h['src'],h['sp'])][h['fb']].append(h['rawnet']/h['un'])
            if h['sp']==0 and h['shuf']: ST[h['src']][h['fb']].append(h['stag']/h['rawnet'])
    for k,(a,b) in sorted(G.items(),key=lambda x:-len(x[1][1]))[:8]:
        if len(b)>=5 and len(a)>=5: print('   hit/unmitigated',k,len(a),len(b),f'{st.median(a):.4f} {st.median(b):.4f} ratio {st.median(b)/st.median(a):.3f}')
    for k,(a,b) in sorted(ST.items(),key=lambda x:-len(x[1][1]))[:6]:
        if len(b)>=5 and len(a)>=5:
            A,B=st.median(a),st.median(b); print('   staggered share',k,len(a),len(b),f'{A:.3f} {B:.3f} rating x{B/(1-B)/(A/(1-A)):.2f}')
