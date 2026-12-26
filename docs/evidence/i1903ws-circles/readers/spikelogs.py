"""spikelogs.py: Shattering Frostspike in the stored logs: from each cast's end to the strike, where the Shivercores appear, how far each player stands from them at the strike, who is hit, and what the players near them do in the second before."""
from logbase import *
allr=[]; dt=[]; n=0; nh=0; dmg=[]
for run in RUNS:
    try: L=Log(run)
    except Exception as x: print(run,'not read',repr(x)[:80]); continue
    C=[L.t(e) for e in L.ev('Casts','Enemies',None,None) if e.get('abilityGameID')==1235783 and e['type']=='cast']
    B=[L.t(e) for e in L.ev('Casts','Enemies',None,None) if e.get('abilityGameID')==1235783 and e['type']=='begincast']
    S=[(L.t(e),e) for e in L.ev('Summons','Enemies',None,None) if L.ent(e.get('targetID'))==244759] if True else []
    H=[e for e in L.ev('DamageTaken','Friendlies',None,None) if e.get('abilityGameID')==1235795 and e.get('targetID') in L.pl]
    n+=len(C); nh+=len(H)
    boss=[a for a in L.A if L.ent(a)==244100]
    core=[q for q in L.P if isinstance(q,str) and L.ent(int(q.split('.')[0]))==244759]
    print(run,'casts',len(C),'summons',len(S),'hits',len(H),'cores with positions',len(core))
    for e in H: dmg.append((run,round(L.t(e),1),L.spec(e['targetID']),e.get('amount'),e.get('absorbed'),e.get('unmitigatedAmount'),e.get('maxHitPoints')))
    first={q:L.P[q][0] for q in core if L.P[q]}
    for c in C:
        near=[(q,v) for q,v in first.items() if c-.2<=v[0]<=c+12]
        hs=[L.t(e)-c for e in H if 0<=L.t(e)-c<4]
        dt+= hs
        for q,v in near:
            for g in L.pl:
                p=L.at(g,c+1.0,.8)
                p0=L.at(g,c,.8)
                if p: allr.append((math.dist(p,v[1:]),math.dist(p0,v[1:]) if p0 else None,any(e['targetID']==g and 0<L.t(e)-c<4 for e in H),L.spec(g),run,round(c,1),round(v[0]-c,1)))
print('casts',n,'hits',nh,'strike after the cast s',sorted(round(x,2) for x in dt)); print('hits',*dmg,sep='\n  ')
allr.sort(); print('read',len(allr)); print('within 9 yd of a core at the strike (yd at strike, yd at cast end, hit, spec, run, cast, core first seen after)'); 
for r in allr:
    if r[0]<9: print('  ',f'{r[0]:.1f}',f'{r[1]:.1f}' if r[1] else '-',*r[2:])
