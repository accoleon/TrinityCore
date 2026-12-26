"""freewalk.py SET...: walks of a freeing cast's caster over an area's edge (`root_walk`, `crossing` with frees), what followed, and freeing casts refused at such an edge (158).
Then every member off the tank held as Pulverize landed and hit: whether Blessing of Freedom was ready in the party 2.6 s and more before the landing, where its caster stood, held or not."""
import sys,math
from ev import *
from pair import pairs
from sec import at
SP={'250':'Blood','65':'Holy','71':'Arms','262':'Elemental','261':'Subtlety'}
tot=C.Counter()
for d in sys.argv[1:]:
    for S in base.keys(d):
        nm=lambda g:SP.get(str(S['members'].get(g,('?','?'))[1]),'?');by={m[0]:g for g,m in S['members'].items()};E=S['ev'];tot['fights']+=1
        dead=lambda g,t:any(q==g and t<y<t+12 for y,q in S['dead'])
        hit=lambda g,t:[round(r[0]-t,1) for r in S['taken'] if r[1]==g and r[4]==1240280 and t<r[0]<t+10]
        for x in E:
            if x[3]=='root_walk':
                t,p=x[0],x[4];g=by.get(p['target']);tot['walks']+=1
                fr=[(round(y[0]-t,1),nm(y[1]),y[4]['cast_result']) for y in E if y[3]=='root_free' and t<y[0]<t+8 and y[4].get('target_guid')==g]
                end=[(round(y[0]-t,1),y[4].get('why')) for y in E if y[1]==x[1] and y[4].get('what')=='crossing_end' and t<=y[0]<t+8][:1]
                go=[round(y[0]-t,1) for y in E if y[1]==x[1] and y[4].get('what')=='crossing' and t-.2<=y[0]<t+8 and y[4].get('frees')][:1]
                free=[round(y[0]-t,1) for y in E if y[1]==g and y[4].get('what')=='root_ended' and t<=y[0]<t+12][:1]
                tot['walks begun']+=bool(go);tot['walks followed by a freeing cast']+=any(f[2]==0 for f in fr);tot['walks, target hit']+=bool(hit(g,t));tot['walks, caster hit']+=bool(hit(x[1],t));tot['walks, target dead']+=dead(g,t)
                print(' walk',d+S['label'],round(t,1),nm(x[1]),'->',nm(g),'%.0f yd'%p['yd'],'strike in',p['strike_ms'],'exposed' if p['exposed'] else '','| begun',go,'ended',end,'| freeing casts',fr,'| hold over',free,'| hit: target',hit(g,t),'caster',hit(x[1],t),'dead',dead(g,t),dead(x[1],t))
            if x[3]=='root_free' and x[4]['cast_result']==158:
                t=x[0];g=x[4]['target_guid'];tot['refused 158']+=1
                a=[(round(y[0]-t,1),y[3],nm(y[1])) for y in E if y[3] in('root_walk','root_order') and t<=y[0]<t+8 and (y[4].get('target')==S['members'].get(g,('',))[0])][:4]
                tot['refused, a walk or another cast for the target follows']+=bool(a)
                print(' refused',d+S['label'],round(t,1),nm(x[1]),'->',nm(g),'then',a,'hit',hit(g,t),'dead',dead(g,t))
        for w,ms,b,land,A in pairs(S):
            for g,m in S['members'].items():
                if g==S['tank']: continue
                e=[x for x in E if x[1]==g and x[3]=='hazard' and x[4].get('what') in('root_held','root_ended') and w-4<=x[0]<=land-.05]
                if not e or e[-1][4]['what']!='root_held' or not any(r[4]==1240280 and r[1]==g and abs(r[0]-land)<1 for r in S['taken']): continue
                h=S['healer'];used=[x[0] for x in E if x[1]==h and x[3]=='root_free' and x[4]['spell']==1044 and x[4]['cast_result']==0 and x[0]<=land]
                ready=not used or used[-1]+25<=land-2.6
                po,ph=at(S,g,land-3),at(S,h,land-3);hh=[x for x in E if x[1]==h and x[3]=='hazard' and x[4].get('what') in('root_held','root_ended') and x[0]<=land-2.6]
                heldh=bool(hh) and hh[-1][4]['what']=='root_held' and hh[-1][0]>land-14
                tot['held and hit']+=1;tot['held and hit, Freedom ready, its caster free']+=ready and not heldh
                print(' HELD AND HIT',d+S['label'],round(land),nm(g),'Freedom','ready' if ready else 'used %.1f s before'%(land-used[-1]),'| healer','held' if heldh else 'free','%.0f yd'%math.dist(po,ph) if po and ph else '?','| dead',dead(g,land-1))
print(dict(tot))
