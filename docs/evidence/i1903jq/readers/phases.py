"""phases.py RUN.. - each overlap: seconds from the decision to the commit of the pull, to its first creature engaged, to the joining; how it ended"""
import sys; from lib import *
for n in sys.argv[1:]:
    T=C.defaultdict(list); ex=[]
    for s,p in load(n).items():
        o=None
        for t,k,K,x in p['rows']:
            if K=='pull.leftover' and x['result']=='overlap': o=dict(t=t,yd=x.get('beside_yd') or 0,rp=x.get('route_pull'),n=x.get('beside'))
            elif not o: continue
            elif K=='pull.pull' and x.get('result')=='pulling': o.setdefault('c',t-o['t'])
            elif K=='pull.chain' and x['result'] in('begin','nothing_to_gather'): o.setdefault('g',x['result'])
            elif K=='pull.engaged': o.setdefault('e',t-o['t'])
            elif K=='pull.leftover': 
                if x['result'] in('joined','dead','overlap_long','no_pull','fight_death'):
                    o['j']=t-o['t']; T[p['level'],x['result'],o.get('g')].append(o); ex.append((s,x['result'],o)); o=None
    print(n)
    m=lambda v: round(st.median(v),1) if v else None
    for k,v in sorted(T.items(),key=str): print('  ',k,len(v),'median yd',m([o['yd'] for o in v]),'commit',m([o['c'] for o in v if 'c' in o]),'first engaged',m([o['e'] for o in v if 'e' in o]),'end',m([o['j'] for o in v]),'sum',round(sum(o['j'] for o in v)))
    for e in sorted(ex,key=lambda e:-e[2]['j'])[:12]: print('     ',e[0],e[1],{a:round(b,1) if isinstance(b,float) else b for a,b in e[2].items()})
