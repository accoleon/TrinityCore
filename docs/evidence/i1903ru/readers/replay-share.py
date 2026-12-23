"""The recorded decisions projected with DRAW_TANK_SHARE at several values and the draw longer or shorter: the tank's chance, what crosses the limit"""
import cmp,replay,plib,pickle,math,sys,ctypes
from replay import *
E=pickle.load(open('ends.pkl','rb')); D=ctypes.c_double
def setlib(sub):
    n='s'+str(abs(hash(tuple(sub))))[:8]; L=plib.lib(None,n,sub); L.removers.argtypes=[ctypes.c_int,D]; L.removers(1,15.); L.raise_=L['raise']; L.raise_.argtypes=[ctypes.c_int,D,D]
    cmp.L=L; replay.L=L; return L
OUT={}
for v in (0.35,0.6,0.75,0.85,1.0):
    setlib([('DRAW_TANK_SHARE = 0.85',f'DRAW_TANK_SHARE = {v}')]); X=[]
    for r in ROWS:
        m=model_targets(r)
        if m: X.append((r,both(r,m[0],E)[1]))
    OUT[v]=X
    for lv in (20,24):
        q=[(r,x) for r,x in X if r['lv']==lv and r['cut']>3]
        ex=sum(x['tank']*min(1,r['cut']/max(r['kill'],1)) for r,x in q); od=sum(1 for r,x in q if r['died'] and r['died'][0][1]=='Blood'); an=sum(any(m=='Blood' for t,m in r['died']) for r,x in q)
        ll=sum((math.log(max(1e-6,1-math.exp(-x['tank']*min(1,r['cut']/max(r['kill'],1))))) if r['died'] and r['died'][0][1]=='Blood' else -x['tank']*min(1,r['cut']/max(r['kill'],1))) for r,x in q)
        lim=lambda r:r['d'].get('max_death_chance',.25)
        print(f"share {v} +{lv}: decisions {len(q)} tank deaths expected {ex:.1f} first deaths {od} (died in the fight {an}) ll {ll:.1f} | mean chance {sum(x['x'] for r,x in q)/len(q):.3f} over the limit {sum(x['x']>lim(r) for r,x in q)} of the forced {sum(x['x']>lim(r) and bool(r['forced']) for r,x in q)}")
pickle.dump(OUT,open('share.pkl','wb'))
