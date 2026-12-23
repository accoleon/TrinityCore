import sys,collections as C;sys.path.insert(0,'readers')
from mj import load
d=sys.argv[1]
tot=C.Counter()
for P in load(d):
    R=[];ticks=C.defaultdict(list);kick=[];sp=C.defaultdict(lambda:[1e9,0])
    for e in P['ev']:
        q=e[4]
        if e[3]=='taken' and q['spell']==1238725: ticks[q['source_guid'][-5:]].append(e)
        if e[3] in('enemy_cast_begin','enemy_cast') and q.get('spell')==1238687: R.append((round(e[0],1),e[3],{k:v for k,v in q.items() if k not in('party','map','spell','spell_name','caster')}))
        if e[2]=='rotation' and e[3] in('interrupt','interrupt_outcome') and q.get('spell')==1238687: kick.append((round(e[0],1),e[3],q.get('what') or q.get('result'),q.get('victim_guid')))
        if e[2]=='damage' and e[3]=='done' and q['target_entry']==245855:
            a=sp[q['target_guid'][-5:]];a[0]=min(a[0],e[0]);a[1]=e[0]
    print('=====',P['s'],P['lv'],'spirits',{k:(round(v[0]),round(v[1])) for k,v in sp.items()})
    # casts landed: group ticks per caster gap>3
    for g,L in ticks.items():
        k=[]
        for e in L:
            if k and e[0]-k[-1][-1][0]<3: k[-1].append(e)
            else: k.append([e])
        for w in k:
            tot['landed']+=1; tot['ticks']+=len(w); 
            print('   landed',g,round(w[0][0],1),'ticks',len(w),'rem',sum(x[4]['health_removed'] for x in w)//1000,'k; tick max%',round(max(100*x[4]['damage']/x[4]['max_hp'] for x in w)),'killed',[P['mem'][x[1]] for x in w if x[4].get('killed')])
            tot['killed']+=sum(bool(x[4].get('killed')) for x in w)
    tot['begin']+=sum(r[1]=='enemy_cast_begin' for r in R);tot['kicks']+=sum(k[2]=='kick' for k in kick);tot['interrupted']+=sum(k[2]=='interrupted' for k in kick)
    print('  begins',[ (r[0],r[1][10:]) for r in R]); print('  kicks',kick)
    if R: print('  ex',R[0])
print(tot)
