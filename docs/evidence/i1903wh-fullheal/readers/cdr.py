"""cdr.py: what can have taken the recovery of Lay on Hands down between two uses: armaments that faded or were replaced on the healer, and Holy Power paid; ours and the logs."""
import sys,glob,pickle,collections as C
sys.path.insert(0,'.')
from ours_loh import load
A=(432502,432496)
for f in('vx','vn'):
    c,K=load(f+'/ev.sqlite'); R=[]
    for k in K:
        z0=k['z']; 
        for a,b in zip(k['loh'],k['loh'][1:]):
            ar=C.Counter((s,w) for s,w in c.execute(f"select spell,what from member_aura where guid=? and spell in{A} and t between ? and ?",(k['h'],a[0],b[0])))
            sp=c.execute("select count(*) from event_row where guid=? and feature='rotation' and type='cast_verified' and json_extract(payload,'$.spell') in(85673,85222,53600,415091,432459,156322) and t between ? and ?",(k['h'],a[0],b[0])).fetchone()[0]
            R.append((round((b[0]-a[0])/1000),k['name'],round((a[0]-z0)/1000),dict(ar),sp))
    R.sort(key=lambda x:x[0]); print(f,*R[:14],sep='\n')
    print('  a key:',C.Counter((s,w) for s,w in c.execute(f"select spell,what from member_aura where spell in{A} and guid in({','.join(str(k['h']) for k in K)})")))
for f in sorted(glob.glob('logs/*.pkl')):
    d=pickle.load(open(f,'rb')); pl=d['pl']; h=[i for i,p in pl.items() if p['spec']=='Paladin-Holy']
    if not h: continue
    h=h[0]; z=d['zero']; cs=[e for e in d['T']['Casts','Friendlies'] if e['type']=='cast' and e.get('sourceID')==h]; end=cs[-1]['timestamp']
    nm=lambda a:(d['ab'].get(a).get('name') if isinstance(d['ab'].get(a),dict) else d['ab'].get(a))
    L=[e['timestamp'] for e in cs if e.get('abilityGameID') in(633,471195)]; P=[z]+L+[end]
    for a,b in zip(P,P[1:]):
        ar=C.Counter(e['type'] for e in d['T']['Buffs','Friendlies'] if e.get('targetID')==h and e.get('sourceID')==h and e.get('abilityGameID') in A and a<e['timestamp']<b)
        n=C.Counter(nm(e['abilityGameID']) for e in cs if a<e['timestamp']<b)
        print(d['ref'],round((a-z)/1000),'to',round((b-z)/1000),'gap',round((b-a)/1000),dict(ar),{x:n[x] for x in('Word of Glory','Shield of the Righteous','Light of Dawn','Sacred Weapon','Holy Bulwark')})
