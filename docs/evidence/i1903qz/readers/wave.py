import pickle,math,collections as C
q=pickle.load(open('/tmp/qz.pkl','rb')); o=pickle.load(open('/tmp/ourstops.pkl','rb'))
def td(x): return next((math.hypot(m['x']-x['x'],m['y']-x['y']) for m in x['mem'].values() if m['role']=='tank'),0)
for n,r in(('before',o),('wave',q)):
    for a,b in((0,30),(30,999)): print(n,'Arc, tank distance',a,b,dict(C.Counter(x['end'] for x in r if x['spell']==1297778 and a<=td(x)<b)))
last=C.defaultdict(float); first={}
for x in q:
    if x['entry']==245139: last[x['inst']]=max(last[x['inst']],x['t']); first.setdefault(x['inst'],x['t'])
print('last Mystic cast s',dict(last)); print('spells',C.Counter(x['spell'] for x in q))
for I,T in((6,65.4),(7,205.6)):
    print('--',I,T)
    for x in q:
        if x['inst']==I and x['entry']==245139 and T-16<x['t']<T+3: print('  ',round(x['t']-T,1),x['guid'],x['spell'],x['end'],x.get('by'),x.get('after'))
