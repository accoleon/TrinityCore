"""mat.py PKL DK.pkl: Territorial Matriarchs 241808 striking the tank in one 5 s window, and Mother's Wrath 1238053 bearers in the logs."""
from lib import *
import pickle,json,sys
def show(n,W,end=None): c=C.Counter(len(s) for s in W.values()); print(f'{n:14s} 5 s windows with 1, 2, 3, 4+ Matriarchs striking the tank:',c[1],c[2],c[3],sum(v for k,v in c.items() if k>3))
for rid in ('26968381','22980036','26976463','27177711','26582959','26019547','27217303','27263458'):
    r,end=ref(rid); A,ab=r.master(); pl=r.players(); t=next(i for i,p in pl.items() if p['role']=='tank'); W=C.defaultdict(set)
    try:
        for e in r.events('DamageTaken'):
            if e['type']=='damage' and e.get('targetID')==t and e['abilityGameID']==1 and A.get(e.get('sourceID'),{}).get('gameID')==241808: W[int(r.fs(e['timestamp'])//5)].add(e.get('sourceInstance',0))
        show('log '+rid,W)
    except Exception as x:
        print(rid,str(x)[:80])
    try: B=list(r.events('Buffs','Enemies',hi_s=(400 if rid=='22980036' else None)))
    except Exception: continue
    st={}; last=None; acc=C.Counter()
    for e in B:
        if e['abilityGameID']!=1238053: continue
        x=r.fs(e['timestamp'])
        if last is not None: acc[sum(s>=3 for s in st.values())]+=x-last
        last=x; g=(e['targetID'],e.get('targetInstance'))
        if e['type']=='removebuff': st.pop(g,None)
        elif e['type']!='refreshbuff': st[g]=e.get('stack') or 1
    print('    seconds with N bearers at 3+ stacks',{k:round(v) for k,v in acc.items() if k})
D=pickle.load(open('no.pkl','rb')); O=pickle.load(open('dk.pkl','rb'))
for k,v in D.items():
    if k.startswith('log'): continue
    W=C.defaultdict(set)
    for e in O[v['guid']]:
        if e[2]=='damage' and e[3]=='taken' and 'Territorial' in e[4]:
            d=json.loads(e[4]); W[int((e[0]-v['start'])/5000)].add(d['source_guid'])
    show(k,W)
