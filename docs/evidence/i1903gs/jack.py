"""Roll the Bones results (1214933 one, 1214934 two, 1214935 three, 1214937 Jackpot), Loaded Dice 256171, Keep It Rolling: every Outlaw of the stored runs, then ours."""
from common import *
N={1214933:'one',1214934:'two',1214935:'THREE',1214937:'JACKPOT',256171:'loaded'}
tot=C.Counter()
for r in refs(0):
    for p in [q for q,v in r['who'].items() if v=='Outlaw']:
        L=[(t,k,N[a]) for t,ty,k,a,s,g,_ in r['raw']['auras'] if g==p and ty=='Buffs' and a in N]+[(c[0],'cast',c[4]) for c in r['raw']['casts'] if c[1]==p and c[4] in('Roll the Bones','Keep It Rolling','Adrenaline Rush')]
        L.sort(); print('==',r['level'],r['name'],' '.join('%.0f:%s%s'%(t,{'applybuff':'+','removebuff':'-','refreshbuff':'~','cast':'*'}.get(k,k),n) for t,k,n in L)[:2600])
for s in ours():
    for p in [q for q,v in s['who'].items() if v=='Outlaw']:
        L=[(t,'+' if d['what'] not in('remove','expire','removed') else '-',N[d['spell']]) for t,q,f,x,y,d in s['raw']['rows'] if q==p and f=='metrics.aura' and d['spell'] in N]+[(c[0],'*',c[3]) for c in s['P'] if c[1]==p and c[3] in('Roll the Bones','Keep It Rolling','Adrenaline Rush')]
        L.sort(); print('== ours',s['name'],' '.join('%.0f:%s%s'%x for x in L)[:1500])
