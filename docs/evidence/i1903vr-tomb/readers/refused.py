"""refused.py SET...: every freeing cast refused with SPELL_FAILED_VISION_OBSCURED (158): its target and caster, whether it was given out again within 8 s, whom the next Pulverize hit of the two, who died."""
import sys
from ev import *
n=bad=hits=dead=keys=again=0
for d in sys.argv[1:]:
    for S in base.keys(d):
        keys+=1
        for x in S['ev']:
            if x[3]=='root_free' and x[4]['cast_result']==158:
                t,g,h=x[0],x[4]['target_guid'],x[1];cl=lambda q:S['members'].get(q,('?','?'))[1]
                P={r[1] for r in S['taken'] if r[4]==1240280 and r[1] in(g,h) and t<r[0]<t+10}
                D={q for y,q in S['dead'] if t<y<t+12 and q in(g,h)}
                A=any(y[3]=='root_order' and t<y[0]<t+8 and y[4]['spell']==x[4]['spell'] for y in S['ev'])
                n+=1;bad+=bool(P);hits+=len(P);dead+=len(D);again+=A
                print(d,S['label'],round(t),x[4]['name'],'target',cl(g),'caster',cl(h),'again',A,'hit',[cl(q) for q in P],'dead',[cl(q) for q in D])
print('refused',n,'in',keys,'keys | given out again',again,'| followed by a hit',bad,'hits',hits,'dead',dead)
