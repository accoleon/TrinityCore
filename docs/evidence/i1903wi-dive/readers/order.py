"""order.py FILE.sqlite...: the draw order of the second gather and the first effigy's life; the logs: the second at which the party and each creature of the gather first struck, the Spirit's beside the last one's."""
from hunger import *
print('logs: seconds from the first contact with each creature of the second gather to the first effigy (negative: after the effigy)')
for K in [K for K in map(log,[r for r in RUNS if r not in('22759760','27702609')]) if K['level']>=18]:
    E=[e for e in extra(K)[0] if e[0]>90 and (e[2] or 0)-e[0]>2]
    if not E: continue
    e=E[0][0];L={}
    for t,g,u,en,*_ in sorted(K['taken']+K['dealt'],key=lambda x:x[0]):
        if e-45<t<e+25 and en in(241816,241808,241809,241813,241814,245855): L.setdefault(u,(t,en))
    n={241816:'Striker',241808:'Matriarch',241809:'Yearling',241813:'Gatherer',241814:'Tender',245855:'SPIRIT'}
    print(f"  {K['route']} effigy {e:.0f}: "+' '.join(f"{n[en]}{e-t:.0f}" for u,(t,en) in sorted(L.items(),key=lambda x:x[1][0]) if en!=241809 or 1))
for f in sys.argv[1:]:
    a=[];b=[]
    for K in keys(f):
        E=[e for e in extra(K)[0] if e[0]>90 and (e[2] or 0)-e[0]>2]
        if not E: continue
        e=E[0];r=[(t,d) for t,g,ft,ty,d in K['ev'] if ft=='pull' and e[0]-45<t<e[0]+2 and ty=='chain']
        s=any(d.get('result')=='off_walk_first' and d.get('spawn_id')==11000620 for t,d in r)
        dr=[(round(e[0]-t,1),{11000585:'Strikers',11000579:'Strikers',11000580:'Strikers',11000618:'Yearlings',11000620:'SPIRIT',11000603:'Gatherer'}.get(d.get('spawn_id'),d.get('spawn_id'))) for t,d in r if d.get('result') in('draw','strike_passed')]
        (a if s else b).append(e[2]-e[0]);print('  ',K['label'],'off_walk_first' if s else 'as planned','lived',round(e[2]-e[0],1),dr)
    print(f,'off_walk_first:',len(a),'lived',a and round(q(a),1),'| as planned',len(b),b and round(q(b),1))
