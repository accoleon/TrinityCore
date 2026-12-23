"""the cases of refused.py: (key, pull, at s, yd, s to the end of the fight, s saved, creatures)"""
import re,collections as C
import causes
def cases(Q):
    T=C.defaultdict(C.Counter);N=C.Counter();Y=C.defaultdict(list);R=C.defaultdict(C.Counter);B={}
    for P in Q:
        s=P['s'];end=next((e[0] for e in P['ev'] if e[3]=='keystone_complete'),2500); L=[(e[0],e[4]) for e in P['ev'] if e[2:4]==('pull','leftover') and e[0]<end]
        _,st=causes.run(P,False); boss={e[0] for e in P['ev'] if 0}
        for (t,d),(u,_) in zip(L,L[1:]+[(end,None)]):
            r=d.get('result')
            if r!='refused': R[s][r]+=1; continue
            if d['why']=='not_asked': continue
            for k in {re.sub(r'^\d+:','',x) for x in d['why'].split(',')}: T[k][s]+=u-t
            N[re.sub(r'^\d+:','',d['why'].split(',')[0])]+=1
        for lim in(150,175):
            seen=set();tot=0
            for t,d in L:
                m=re.search(r'(\d+):far',str(d.get('why') or ''))
                if not m or m.group(1) in seen or not 120<d['beside_yd']<=lim: continue
                g=next(((a,b) for a,b,k,w in st if a>=t-1),None)
                if not g or g[0]-t>90: continue
                seen.add(m.group(1)); walk=d['beside_yd']/7; got=min(max(0,g[0]-t),walk,g[1]-g[0]); tot+=got; Y[lim].append((s,int(m.group(1)),round(t),round(d['beside_yd']),round(g[0]-t),round(got),d.get('creatures')))
            B[s,lim]=tot
    ks=[P['s'] for P in Q]
    return Y[175]
