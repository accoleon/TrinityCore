"""swing22.py FILE: every swing of an unstruck creature at the healer: creature, its earlier victims, who damaged or healed before; and all deaths of the set to the end of the archive, and key vn read to second 212."""
from pool import *
import contact
f=sys.argv[1]
for K in keys(f):
    l=K['label'].split()[1];M=K['members']
    dead=[(round(t,1),str(x)) for t,x in K['dead']]
    if dead: print(l,'deaths (any second)',dead)
    o=[x for x in unstruck(K)[0] if x[1]=='healer']
    if not o: continue
    x=o[0];u=x[3];F,A=first(K);he=next(g for g in M if M[g][2]=='healer');tk=tankof(K)
    print(l,'swing',round(x[0],2),K['unit'][u][1],'spawn row',u,'| tank first',round(F.get(u,-1),2),'| struck by',sorted((round(t,2),M[g][2],sp) for g,(t,sp) in A.get(u,{}).items())[:4])
    ev=[(round(t,2),ty,d.get('spell'),d.get('target')) for t,g,fe,ty,d in K['ev'] if g==he and x[0]-4<t<x[0]+.1 and ty in('cast_verified','heal_waits','aftercare')]
    print('    healer before:',ev,'| in combat since',[round(a,2) for q,a,b,z in K['combat'] if q==u][:1])
