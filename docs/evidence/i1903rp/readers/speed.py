import pickle,math,sys
from collections import Counter,defaultdict
from norm import at
G=[g for g in pickle.load(open('gathers.pkl','rb')) if g['stand'] and g['stand']-g['contact']>=5]
med=lambda x:sorted(x)[len(x)//2] if x else float('nan')
def bins(g):
    o=[];t=g['contact']
    while t+0.5<=g['stand']:
        a,b=at(g['track'],t),at(g['track'],t+0.5)
        if a and b: o.append((t,math.dist(a,b)/0.5))
        t+=0.5
    return o
def da(g,t,ids=(48265,)):
    return any(s in ids and 0<=t-ct<10 for ct,s,*_ in g['casts'])
for side,sel in (('logs',lambda g:g['side']=='logs'),('ours +20',lambda g:g['side']=='ours' and g['lv']==20),('ours +24',lambda g:g['side']=='ours' and g['lv']==24)):
    L=[g for g in G if sel(g)]; B=[(g,t,v) for g in L for t,v in bins(g)]; V=[v for _,_,v in B]; n=len(V)
    dl=[g['stand']-g['contact'] for g in L]
    path=[sum(v*.5 for t,v in bins(g)) for g in L]; 
    H=Counter('stop <2' if v<2 else '2-5' if v<5 else '5-7.5' if v<7.5 else '7.5-10' if v<10 else '10-13' if v<13 else '13-40' if v<40 else 'jump' for v in V)
    print(f'== {side}: {len(L)} gathers, draw {med(dl):.1f} s, creatures {med([g["n"] for g in L])}, yards {med(path):.0f}, mean speed {sum(path)/(n*.5):.2f}, median {med(V):.1f}, moving median {med([v for v in V if v>=2]):.1f}')
    print('   share of time',{k:round(100*H[k]/n) for k in('stop <2','2-5','5-7.5','7.5-10','10-13','13-40','jump')}, 'Deaths Advance up',round(100*sum(da(g,t) for g,t,v in B)/n),'% casts per gather',round(sum(1 for g in L for c in g['casts'] if c[1]==48265 and g['contact']-3<=c[0]<g['stand'])/len(L),2))
    print('   speed when moving, DA up',round(med([v for g,t,v in B if v>=2 and da(g,t)] or [0]),1),'not up',round(med([v for g,t,v in B if v>=2 and not da(g,t)] or [0]),1))
    if '-v' in sys.argv:
        for g in L: b=bins(g); print('    ',g['id'],g['lv'],round(g['contact'])if g['side']=='logs' else int(g['contact']*1000),f"n {g['n']} draw {g['stand']-g['contact']:.1f} stop s {sum(.5 for t,v in b if v<2):.1f} yd {sum(v*.5 for t,v in b):.0f}")
