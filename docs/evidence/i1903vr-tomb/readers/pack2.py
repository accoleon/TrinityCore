"""pack2.py: the pack's end with one bound for all three: from the Avatar's first blow to the last blow on the last creature of the pack, not cut off at Sentinel of Winter's pull.
Logs are read again up to 200 s after the Avatar's death."""
from ev import *
from pack import pack
import sqlite3,pathlib,pickle,os,sys
L,O=allsets();N=[(d+S['label'],S) for d in sys.argv[1:] or('wc','wd') for S in base.keys(d)]
P='../logend.pkl'
if os.path.exists(P): E=pickle.load(open(P,'rb'))
else:
    m=base.MC();cache=m.WclCache(pathlib.Path('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs'));E={}
    for run in RUNS:
        S=base.log(run);lo,hi,K,f,l,ent=pack(S);r=m.resolve_ref(run,cache);A,ab=r.master();k={}
        for e in r.events('DamageDone','Friendlies',lo-30,hi+200,check=False):
            if e['type']=='damage' and e.get('targetID'):
                u=f"{e['targetID']}.{e.get('targetInstance',0) or 0}"
                if u in K: x=k.setdefault(u,[0,0,K[u][0]]);x[0]=r.fs(e['timestamp']);x[1]+=(e.get('amount') or 0)+(e.get('absorbed') or 0)
        E[run]=(lo,hi,S['to'],k)
    pickle.dump(E,open(P,'wb'))
R=C.defaultdict(list)
for run,(lo,hi,to,k) in E.items():
    R['logs'].append((max(x[0] for x in k.values())-lo,hi-lo,to-lo,max((x[0]-lo for x in k.values() if x[2]==241911),default=0),sum(x[1] for x in k.values() if x[2]==241911)/1e6,sorted((round(x[0]-lo),x[2]) for x in k.values())[-2:]))
for n,S in O+N:
    c=sqlite3.connect(f'file:../{n[:2]}/{n[:2]}.sqlite?mode=ro',uri=True);lo,hi,K,f,l,ent=pack(S)
    e={u:((t-S['start'])/1000-lo if t else None,by) for u,t,by in c.execute('select unit,end_ms,end_by from creature_combat where run_id=? and instance_id=? order by begin_ms',(S['run'],S['instance'])) if u in K}
    en=[(x[0],K[u][0]) for u,x in e.items() if x[0] and x[1]=='killed'];al=[K[u][0] for u,x in e.items() if x[1]!='killed']
    if not en: continue
    rm=max((t for t,q in en if q==241911),default=None);
    R['ul' if n[:2]=='ul' else 'other whole keys' if n[:2] in('uj','uq') else 'staged'].append((max(t for t,q in en),hi-lo,S['to']-lo if S['boss'] else None,rm or 0,0,sorted((round(t),q) for t,q in en)[-2:]+([('alive at the end',al)] if al else [])))
q=lambda v:f"{st.median(v):.0f}/{st.mean(v):.0f} (p90 {sorted(v)[int(.9*(len(v)-1))]:.0f})" if v else '-'
for k,v in R.items():
    print(k,len(v),'pack end',q([x[0] for x in v]),'| without the Rumbler',q([max([t for t,e in x[5] if t!='alive at the end' and e!=241911] or [0]) for x in v]),'| Avatar',q([x[1] for x in v]),'| Sentinel pulled',q([x[2] for x in v if x[2]]),'| Rumbler dead',q([x[3] for x in v]),'| after the pull',sum(x[3]>x[2] for x in v if x[2]),'of',sum(bool(x[2]) for x in v))
for k,v in R.items(): print(k,[(round(x[0]),x[2] and round(x[2]),x[5]) for x in v][:30])
