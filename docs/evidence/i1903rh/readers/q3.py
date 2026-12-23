import pickle,collections,statistics as st
X=pickle.load(open('norm.pkl','rb'))
from plan import role
from norm import bell,TH,SP
R=collections.defaultdict(list); hit=collections.defaultdict(list); order=collections.defaultdict(collections.Counter)
for q in X:
    B=bell(q)
    T=sorted([e for e in q['taken'] if e['s']==TH],key=lambda e:e['t'])
    for i,b in enumerate(B):
        a=B[i-1] if i else -5
        W=[e for e in T if a<e['t']<=b]
        if not W or any(a<t<b-.5 for t,m in q['death']): continue
        c=collections.Counter(e['m'] for e in W)
        R[q['src']].append((len(W),max(c.values()),max([v for k,v in c.items() if k!='Blood'] or [0]),W[-1]['t']-W[0]['t'],c['Blood'],b-W[-1]['t'], sum((e['dmg']+e['ab']+e['over'])/q['mx'][e['m']]*100 for e in W if e['m']!='Blood')))
        for e in W:
            hit[q['src'],e['m']].append((e['dmg']+e['ab']+e['over'])/q['mx'][e['m']]*100)
for s in('log','ours'):
    v=R[s]; print(s,'volleys',len(v),'throws/volley %.1f'%st.mean(x[0] for x in v),'most on one non-tank',dict(sorted(collections.Counter(x[2] for x in v).items())),'share with 3+ on one %.2f'%(sum(x[2]>=3 for x in v)/len(v)),'on tank %.1f'%st.mean(x[4] for x in v),'span %.1f'%st.mean(x[3] for x in v),'last->bellow %.1f'%st.mean(x[5] for x in v),'throw %% on the four a volley %.0f'%st.mean(x[6] for x in v))
for k,v in sorted(hit.items()): print(k,len(v),'med %.0f mean %.0f'%(st.median(v),st.mean(v)))
