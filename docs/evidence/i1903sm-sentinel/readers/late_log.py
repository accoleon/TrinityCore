"""late_log.py: the cores that outlive the first 30 s after their Frostspike, and where the logged boss casts Raging Squall"""
from lg import load,RUNS
from gt_log import fight
from cyc_log import *
for r in RUNS:
    o=load(r); f=fight(o)
    if not f: continue
    a,e=f; P=tracks(o,a,e); ev=o['ev']; short=lambda g:o['pl'][g]['spec']
    boss=next(k for k in P if 'Sentinel of Winter' in str(npc(o,k[0]))); tank=next(g for g in o['pl'] if o['pl'][g]['role']=='tank')
    F=[x['s'] for x in ev['CastsEnemies'] if x['abilityGameID']==1235783 and x['type']=='cast' and a<=x['s']<=e]
    Q=[x['s'] for x in ev['CastsEnemies'] if x['abilityGameID']==1235623 and x['type']=='begincast' and a<=x['s']<=e]
    print('##',r,'+%d'%RUNS[r],'squall cast at',[(round(s-a),fm(at(P[boss],s)),'moved in 12 s after',n1(ds(at(P[boss],s),at(P[boss],s+12)))) for s in Q])
    for k in P:
        if 'Shivercore' not in str(npc(o,k[0])): continue
        t=P[k]; dead=t[-1][0]; s0=max([s for s in F if s<=t[0][0]] or [0]); 
        if dead-s0<30: continue
        q=[s for s in Q if s>s0][:1]; pos=t[-1][1:3]
        lv=None
        for i in range(0,80):
            z=s0+i*.5+10
            if z>dead: break
        ds_=['%+d:%s'%(z,n1(ds(at(P[boss],s0+z),pos))) for z in range(10,int(dead-s0)+7,4)]
        cc=[('%.1f'%(x['s']-s0),short(x['sourceID'])[:7],nm(o,x['abilityGameID'])) for x in ev['CastsFriendlies'] if x['abilityGameID'] in(710,51514,118,3355,187650,217832,339,20066,115078,6770,2094,5782,277784,211004,210873,196942) and s0-2<=x['s']<=s0+40 and x['type']=='cast']
        sk=[('%.1f'%(x['s']-s0),x['abilityGameID'],short(x['targetID'])) for x in ev['DamageTakenFriendlies'] if x['abilityGameID'] in(1263590,1263597) and dead<=x['s']<=dead+8 and x['type']=='damage' and x['targetID'] in o['pl']]
        print('   core %s first hit %+.1f dead %+.1f hp %s next squall %s boss yd %s cc %s circle %s'%(fm(pos),t[0][0]-s0,dead-s0,t[-1][3],['%+.1f'%(x-s0) for x in q],ds_,cc,sk))
