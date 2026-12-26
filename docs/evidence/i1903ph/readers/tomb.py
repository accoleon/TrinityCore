# tomb.py DB RUN : how long Glacial Tomb 1241464 holds a member, by its ticks, the wind on it, and Pulverize 1240280 landing on it; the logs beside it
import sys,sqlite3,pickle,statistics as S,os
def runs(ts):
    out=[]
    for t in sorted(ts):
        if out and t-out[-1][1]<3: out[-1][1]=t
        else: out.append([t,t])
    return [b-a for a,b in out]
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); rn=int(sys.argv[2]); allr=[]
for kr,i,route,st in d.execute('select id,instance_id,route,started_ms from keystone_run where run_id=?',(rn,)).fetchall():
    L=[]
    for g,s in d.execute('select guid,spec from keystone_member where keystone_run=?',(kr,)).fetchall():
        L+=runs([t/1000 for t, in d.execute('select t from damage_taken where run_id=? and instance_id=? and guid=? and spell=1241464',(rn,i,g))])
    p=[(round((t-st)/1000),'%d%%'%(100*x/m)) for t,x,m in d.execute('select t,damage,max_hp from damage_taken where run_id=? and instance_id=? and spell=1240280',(rn,i))]
    allr+=L; print(i,route,'tombs',len(L),'ticking s',sorted(round(x,1) for x in L),'Pulverize hits',p)
if allr: print('ours: n %d median %.1f longest %.1f'%(len(allr),S.median(allr),max(allr)))
for r in (24460440,26968381,23320902,23351536,24953478):
    if not os.path.exists(f'log{r}.pkl'): continue
    o=pickle.load(open(f'log{r}.pkl','rb')); T={}; P=0
    for k,E in o['ev'].items():
        for e in E:
            if e.get('targetID') in o['pl'] and e.get('type')=='damage':
                if e.get('abilityGameID')==1241464: T.setdefault(e['targetID'],set()).add(round(e['s'],2))
                if e.get('abilityGameID')==1240280: P+=1
    L=[x for v in T.values() for x in runs(v)]
    print('log',r,'tombs',len(L),'median',L and round(S.median(L),1),'longest',L and round(max(L),1),'Pulverize hits',P)
