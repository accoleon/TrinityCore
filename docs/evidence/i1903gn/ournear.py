import pickle,sys,collections as C
K=pickle.load(open('/tmp/gn/ours.pkl','rb')); spec=sys.argv[1]; ids=dict(x.split(':') for x in sys.argv[2].split(','))
T=C.defaultdict(C.Counter)
for k in K.values():
    g=[x for x,s in k['members'].items() if s==spec][0]; hit=C.defaultdict(set)
    for t,x,d in k['rows']['damage.done']: 
        if d['target_entry']: hit[int(t)].add(d['target_guid'])
    for t,x,d in k['rows']['rotation.cast_verified']:
        if x==g and str(d['spell']) in ids: T[min(12,len(hit[int(t)]|hit[int(t)+1]))][ids[str(d['spell'])]]+=1
for m in sorted(T): 
    z=sum(T[m].values()); print('%2d enemies n %4d'%(m,z),'  '.join('%s %2.0f%%'%(n,100*T[m][n]/z) for n in dict.fromkeys(ids.values())))
