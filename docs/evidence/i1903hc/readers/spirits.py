"""spirits.py PKL...: every Spirit of Hunger before The Hoardmonger by spawn: seconds two or more are alive in the fight at once, and the first deaths of a party beside the Spirits alive."""
import pickle,sys,collections as C
for f in sys.argv[1:]:
    T=C.defaultdict(lambda:[0,0,0])
    for k in pickle.load(open(f,'rb')).values():
        cr={};sid={}
        for t,g,d in k['rows']['damage.done']:
            if d['target_entry'] not in(245855,241812):continue
            c=cr.setdefault(d['target_guid'],dict(e=d['target_entry'],a=t,b=t,dead=None));c['b']=t
            if d['killed']:c['dead']=t
        for t,g,d in k['rows'].get('pull.engaged',[]):
            if d['entry']==245855:sid[d['guid']]=d['spawn_id']
        boss=min([c['a'] for c in cr.values() if c['e']==241812],default=9e9)
        S={q:c for q,c in cr.items() if c['e']==245855 and c['a']<boss};end=min(boss,1100)
        dt=[t for t,_,_ in k['rows'].get('death.died',[])];fd=[t for i,t in enumerate(dt) if i==0 or t-dt[i-1]>60]
        n=lambda t:sum(1 for c in S.values() if c['a']<=t<=(c['dead'] or c['b']))
        for s in range(int(end)):T[k['level']][min(n(s),2)]+=1
        print(f.split('/')[-1],k['name'],'+%d'%k['level'],'; '.join('%s %.0f-%.0f%s'%(sid.get(q,'?'),c['a'],c['dead'] or c['b'],'' if c['dead'] else '!') for q,c in sorted(S.items(),key=lambda i:i[1]['a'])),'| first deaths',['%.0f s, %d Spirits'%(t,n(t-1)) for t in fd if t<end])
    print({l:'no Spirit %d s, one %d, two or more %d'%tuple(v) for l,v in T.items()})
