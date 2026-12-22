"""effhold.py PKL..: seconds of accepted Effigy orders (0..90 s) under a threat hold, at a melee gate, and beyond 7 yd"""
import sys; sys.path.insert(0,'rd')
from common import *
from sec import pos,near
for f in sys.argv[1:]:
    tot=th=gate=far=0; ng=C.Counter(); nt=0
    for n,P in pickle.load(open(f,'rb')).items():
        dp=pos(P); xy={int(e[3]):(e[5]['caster_x'],e[5]['caster_y']) for e in P['enemy'] if e[2]==EFFIGY and e[1]=='enemy_cast_begin'}
        for m in ('Outlaw','Feral','Arms'):
            R=[(t,k,d) for t,mm,k,d in P['other'] if mm==m]; iv=[];cur=None
            for t,k,d in R:
                if k!='controller.order' or d.get('kind')!='target': continue
                if d['state']=='accepted':
                    if cur: iv.append((*cur,t))
                    cur=(t,int(d.get('target_guid') or 0)) if d.get('target_entry')==EFFIGY else None
                elif cur and d['state'] in('landed','missed','cancelled','refused'): iv.append((*cur,t)); cur=None
            for a,g,b in iv:
                if a>90 or g not in xy: continue
                tot+=b-a; h=None
                for t,k,d in R:
                    if a<=t<=b and k=='target.threat_hold' and d.get('entry')==EFFIGY:
                        if d['what'].startswith('hold') and h is None: h=t; nt+=1
                        elif not d['what'].startswith('hold') and h is not None: th+=t-h; h=None
                if h is not None: th+=b-h
                if any(a<=t<=b and k=='pull.melee_gate' and d.get('target_entry')==EFFIGY and d['what']=='stand' for t,k,d in R): gate+=b-a; ng[n]+=1
                s=a+3
                while s<b:
                    p=near(dp[m],s); far+=1 if p and ((p[1]-xy[g][0])**2+(p[2]-xy[g][1])**2)**.5>7 else 0; s+=1
    print(f,f'ordered {tot:.0f} s, under a threat hold {th:.0f} s ({nt} times), in an order whose melee spot the gate refused {gate:.0f} s',dict(ng),f'beyond 7 yd after the third second {far} s')
