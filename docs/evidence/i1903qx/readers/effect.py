"""effect.py: chance of a death and kill seconds of each gather a change touches, as recorded and with the change; slope 3 before, 2 after. The other gathers keep their creatures."""
from gproj import *
f=lambda *n:[ENT[x] for k in n for x in ROUTE['blood'][k]]
S=[241816]*3; H=[245855]
def pr(s,t,lv,ents,slope):
    d={**row(s,t),'tank_reach_slope':slope}; r=project(L,s,d,[T(lv,e,0,0,None,1) for e in ents],18,burst=0.); return r['x'],r['kill']
rows=[('bb',24,309,f(8,9)+S+H,f(8,9),'ghoul stays; no chase past the Spirit','5 died, wipe'),('bd',24,295,f(8,9)+H+H,f(8,9)+H,'no chase past the first Spirit; the second (a patrol) still comes','6 died, wipe'),
('bd',24,475,f(8)+S,f(8),'stands short','-'),('bd',24,684,f(8,9)+H,f(8,9),'ghoul stays','-'),('bc',24,311,f(8,9)+S,f(8,9),'ghoul stays','-'),
('ac',20,175,f(8,9)+H,f(8,9),'no chase past the Spirit','-'),('ad',20,173,f(8,9)+H,f(8,9),'no chase past the Spirit','-')]
print('key level start change | before: creatures chance kill | after: creatures chance kill | recorded'); sv={20:0,24:0}
for s,lv,t,a,b,why,rec in rows:
    x,k=pr(s,t,lv,a,3); y,q=pr(s,t,lv,b,2); sv[lv]+=q-k; print(f'{s} +{lv} {t} {why} | {len(a)} {x:.2f} {k:.0f} s | {len(b)} {y:.2f} {q:.0f} s | {rec}')
print('kill seconds changed, sum over the four keys:',{k:round(v) for k,v in sv.items()})
