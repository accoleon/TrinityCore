"""Recorded decisions: the share of the draw 0.35 and 0.85, the draw as projected and 4 s longer: chance, and the decisions that cross their limit"""
import cmp,replay,plib,pickle,math,ctypes
from replay import *
E=pickle.load(open('ends.pkl','rb')); D=ctypes.c_double
R={}
for v,add in ((.35,0),(.85,0),(.85,4)):
    L=plib.lib(None,'v%d'%(v*100),[('DRAW_TANK_SHARE = 0.85',f'DRAW_TANK_SHARE = {v}')]); L.removers.argtypes=[ctypes.c_int,D]; L.removers(1,15.); L.raise_=L['raise']; L.raise_.argtypes=[ctypes.c_int,D,D]; cmp.L=L; replay.L=L
    for i,r in enumerate(ROWS):
        m=model_targets(r)
        if not m: continue
        o=r['d']['proj_draw_s']; r['d']['proj_draw_s']=o+add*(o>13.01); R[v,add,i]=both(r,m[0],E)[1]; r['d']['proj_draw_s']=o
base={i:R[.35,0,i] for i in range(len(ROWS)) if (.35,0,i) in R}
for k in ((.85,0),(.85,4)):
    for lv in (20,24):
        I=[i for i in base if ROWS[i]['lv']==lv]
        d=[R[k+(i,)]['x']-base[i]['x'] for i in I]; big=[i for i in I if ROWS[i]['chosen']>=8]
        cr=[(ROWS[i]['s']+ROWS[i]['k'],round(ROWS[i]['t']),ROWS[i]['d']['route_pulls'],'beside %d'%ROWS[i]['beside'],round(base[i]['x'],3),round(R[k+(i,)]['x'],3),'forced' if ROWS[i]['forced'] else '',[(m) for t,m in ROWS[i]['died']][:3]) for i in I if base[i]['x']<=ROWS[i]['d'].get('max_death_chance',.25)<R[k+(i,)]['x']]
        print(k,lv,'decisions',len(I),'chance more: mean %.4f most %.3f; of gathers of 8+ (%d) mean %.4f, the tank alone %.4f'%(sum(d)/len(d),max(d),len(big),sum(R[k+(i,)]['x']-base[i]['x'] for i in big)/len(big),sum(R[k+(i,)]['tank']-base[i]['tank'] for i in big)/len(big)),'cross the limit',cr)
