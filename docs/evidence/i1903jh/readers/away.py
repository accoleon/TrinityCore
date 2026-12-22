"""away.py RUN..: every second from each gather's begin to 30 s after its stand (or the next gather's begin): a living member (not the tagger before the stand) over 25 yd from
the living tank; grouped by what kept it: the way lane's hold/letting go about a creature, its wait order with the point reached, an errand, walking."""
from common import *
from stands import gathers
import os
for run in sys.argv[1:]:
    D=load(run); T=C.Counter(); N=C.defaultdict(set); W1=C.Counter(); Dth=C.Counter(); seq=[]; per=C.Counter()
    for (R,s),P in D.items():
        ro=roles(P); G={v:g for g,v in ro.items()}; Q=gathers(P); way=C.defaultdict(list); wait=C.defaultdict(list); err=C.defaultdict(list); dead=C.defaultdict(list); tag={}
        for t,g,k,p,x,y in P['ev']:
            if k=='way.round': d=json.loads(p); way[g].append((t,d['result'],d['spawn_id'],d['patrol'],d['entry']))
            elif k=='controller.order' and '"pull_chain"' in p: d=json.loads(p); wait[g].append((t,d['state'],d.get('spot_x'),d.get('spot_y'),d.get('step')))
            elif k=='controller.order' and '"gate"' in p: d=json.loads(p); err[g].append((t,d['state']))
            elif k=='death.died': dead[g].append(t)
            elif k=='pull.chain' and '"tag"' in p: tag.setdefault(g,[]).append(t)
        def last(L,t): 
            i=bisect.bisect_right([q[0] for q in L],t); return L[i-1] if i else None
        for i,q in enumerate(Q):
            end=min(q['S']+30000,Q[i+1]['b'] if i+1<len(Q) else 1e18)
            for m in('heal','feral','arms','rogue'):
                g=G[m]; istag=any(q['b']-1000<=t<=q['S'] for t in tag.get(g,[]))
                for t in range(q['b'],int(end),1000):
                    if istag and t<q['S']+2000: continue
                    dd=[u for u in dead[g] if u<=t]
                    a,b,T0=at(P,g,t),at(P,g,t+1000),at(P,G['tank'],t)
                    if dd and (not a or d2(at(P,g,dd[-1]),a)<1): continue
                    if any(u<=t<=u+20000 for u in dead[G['tank']]): continue
                    if not a or not T0 or not b: continue
                    yd=d2(a,T0); ph='gather' if t<q['S'] else 'stand+30'
                    if yd<=25: continue
                    v=d2(a,b); w=last(way[g],t); o=last(wait[g],t)
                    if w and (w[1] in('hold','back') and t-w[0]<8000 or w[1] in('gave_up','too_long') and v<2 and t-w[0]<8000): c=('held by a creature, '+('patrol' if w[3] else 'standing') ,w[2])
                    elif w and w[1] in('round','trail') and t-w[0]<15000: c=('led round',w[2])
                    elif (e:=last(err[g],t)) and e[1] not in('landed','cancelled','missed') : c=('errand',0)
                    elif v>=3: c=('walking',0)
                    else: c=('stands, wait order open' if o and o[1] in('issued','accepted') and o[4]=='wait' else 'stands',0)
                    T[ph,c[0]]+=1; N[ph,c[0]].add((s,i)); per[s,i,m,c]+=1; W1[ph,c]+=1
    print('RUN',run)
    for k,v in T.most_common(): print('  ',k,v,'member-s in',len(N[k]),'gathers')
    print('  by creature',[(k[0],k[1][1],v) for k,v in W1.most_common(40) if k[1][1]][:14])
    print('  most of one member',per.most_common(16))
