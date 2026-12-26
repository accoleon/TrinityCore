# Earth Bolt 1241214: casts and hits per Earthwhisper Tender, gaps, log against ours
import pickle,collections as C,sqlite3
from log import q,key,REFS
A=C.defaultdict(list)
def gaps(H,w):
    last={}; W=[]
    for t,s in sorted(H,key=lambda z:z[0]):
        if t-last.get(s,-99)>1: W.append((t,s))
        last[s]=t
    g=[b[0]-a[0] for a,b in zip(W,W[1:]) if a[1]!=b[1] and b[0]-a[0]<30]; A[w,'gap two casters']+=g
    by=C.defaultdict(list)
    for t,s in W: by[s].append(t)
    for v in by.values(): A[w,'gap own']+=[b-a for a,b in zip(v,v[1:]) if b-a<40]
    A[w,'hits']+= [len(W)]
for x in REFS:
    d=pickle.load(open(f'log-{x}.pkl','rb')); T=d['T']; act=d['act']; pl=d['pl']; fs=lambda e:(e['timestamp']-d['zero'])/1000
    gid=lambda i:(act.get(i) or {}).get('gameID')
    gaps([(fs(e),key(e,'source')) for e in T['DamageTaken','Friendlies'] if e.get('abilityGameID')==1241214 and e.get('targetID') in pl],'log')
    ec=[e for e in T['Casts','Enemies'] if e.get('abilityGameID')==1241214]; b=[(fs(e),key(e,'source')) for e in ec if e['type']=='begincast']
    by=C.defaultdict(list)
    for t,s in b: by[s].append(t)
    A['log','begins'].append(len(b)); A['log','casts done'].append(sum(e['type']=='cast' for e in ec)); A['log','kicked'].append(sum(e.get('extraAbilityGameID')==1241214 for e in T['Interrupts','Friendlies']))
    for v in by.values(): A['log','begin to begin of one caster']+=[y-z for z,y in zip(v,v[1:]) if y-z<40]
    A['log','tenders'].append(len({key(e,'target') for e in T['DamageDone','Friendlies'] if gid(e.get('targetID'))==241814}))
for p in ('pb','pg','pd','pn'):
    d=sqlite3.connect(f'file:/home/accoleon/.claude-personal/jobs/dfafac33/tmp/{p}.sqlite?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace'); rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
    H=C.defaultdict(list)
    for t,i,s in d.execute('select t,instance_id,source from damage_taken where run_id=? and spell=1241214',(rn,)): H[i].append((t/1e3,s))
    for v in H.values(): gaps(v,'ours')
    ent={u for u, in d.execute('select id from unit where entry=241814')}
    c=C.Counter(i for i,u in d.execute('select distinct instance_id,unit from creature_combat where run_id=?',(rn,)) if u in ent); A['ours','tenders']+=list(c.values())
for k,v in sorted(A.items()): print(k,q(v),'share <3 s %.2f'%(sum(z<3 for z in v)/len(v)) if 'gap' in k[1] or 'begin to' in k[1] else '')
