"""ends.py FILE.sqlite...: what ends or avoids a dive: no blow at all (outcome of the dive), an ability of the member or of another within the bleed, the Striker's death, else full length."""
from dives import *
WARD={20594:'Stoneform',65116:'Stoneform',1022:'Blessing of Protection',642:'Divine Shield',31224:'Cloak of Shadows',5277:'Evasion',1856:'Vanish',58984:'Shadowmeld',45438:'Ice Block',118038:'Die by the Sword',61336:'Survival Instincts',22812:'Barkskin',19236:'Desperate Prayer',108271:'Astral Shift',1966:'Feint',498:'Divine Protection',6940:'Blessing of Sacrifice',53480:'Roar of Sacrifice',633:'Lay on Hands'}
def main():
    sets=[('logs +20 to +25',[log(r) for r in RUNS if r not in('22759760','27702609')])];sets[0]=(sets[0][0],[K for K in sets[0][1] if K['level']>=20])
    for f in sys.argv[1:]: sets.append((pathlib.Path(f).stem,keys(f)))
    for n,L in sets:
        c=C.Counter();q=C.Counter()
        for K in L:
            for d in trains(K):
                a,b=d['a'],d['b'];end=b+1.2
                hit=any(x[5]+x[6] for x in d['x']);w=[]
                for x in K['casts'] if 'casts' in K else []:
                    if a-3<=x[0]<=end and x[2] in WARD and (x[1]==d['g'] or x[3]==d['g']): w.append((x[0],WARD[x[2]]))
                for x in K.get('aura',()):
                    if a-6<=x[0]<=end and x[2] in WARD and x[1]==d['g'] and x[3]!=0 and x[2]!=20594 or (x[2]==65116 and x[1]==d['g'] and a-1<=x[0]<=end): w.append((x[0],WARD[x[2]]))
                w=[i[1] for i in w];k=d['kill']
                strong=[i for i in w if i in('Stoneform','Blessing of Protection','Divine Shield','Shadowmeld','Vanish','Ice Block','Cloak of Shadows')]
                if not hit: r='no blow: '+(strong[0] if strong else 'Evasion' if 'Evasion' in w else 'missed or immune')
                elif len(d['t'])>=10: r='full length'
                elif strong: r='ended by '+strong[0]
                elif any(g==d['g'] and abs(t-b)<1.5 for t,g in K['dead']): r='member died'
                else: r='ended early, unexplained'
                c[r]+=1
                if len(d['t'])>=10:
                    for i in set(w): q[i]+=1
        N=sum(c.values());print(n,N,'dives:','; '.join(f'{k} {v/N:.0%}' for k,v in c.most_common()));full=c['full length'];print('    in a full bleed:','; '.join(f'{k} {v/full:.0%}' for k,v in q.most_common()))
main()
