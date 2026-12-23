import pickle,collections,statistics as st
X=pickle.load(open('norm.pkl','rb'))
from norm import bell,SP,TH
from q1 import fold
# our stacks: read off the tick's soak events: every 'encounter','soak' + metric; use raw soak landed
def gains(q):
    if q['src']=='log':
        g=[];last={}
        for t,m,n,ty in q['A']:
            if ty=='removedebuff': last[m]=0
            elif ty in('applydebuff','applydebuffstack'):
                g.append((t,m,n)); last[m]=n
        return g
    g=[];
    for t,n,fe,ty,d in q['raw']['ev']:
        if (fe,ty)==('controller','order') and d.get('kind')=='soak' and d.get('state')=='landed': g.append((t,d['bot'],0))
    return g
if __name__=='__main__':
    for q in X:
        B=bell(q); F=fold(q); g=gains(q); mx=q['mx']; o=[]
        for i,b in enumerate(B):
            a=B[i-1] if i else 0
            fr=[c for c in F if a<c['s']<=b]
            ticks=[e for e in q['taken'] if e['s']==SP and a<e['t']<=b]
            d4=sum((e['dmg']+e['ab']+e['over'])/mx.get(e['m'],1e6) for e in ticks if e['m']!='Blood')*100; dt=sum((e['dmg']+e['ab'])/mx.get(e['m'],1e6) for e in ticks if e['m']=='Blood')*100
            unit={'log':148}.get(q['src'],None)
            st4=sum(1 for x in g if a<x[0]<=b)
            thr=[e for e in q['taken'] if e['s']==TH and a<e['t']<=b]
            hpb=[(e['hp']+ (e['dmg'] if q['src']=='x' else e['dmg']))/e['mx'] for e in q['taken'] if e['s'] in(1234681,1235125) and not e['tick'] and abs(e['t']-b)<.6 and e['m']!='Blood' and e['mx']]
            o.append(f"[{b:.0f}: g{st4} ap{len(fr)} tk{len(ticks)} 4:{d4:.0f} T:{dt:.0f} hp {min(hpb)*100 if hpb else -1:.0f}]")
        print(q['id'],' '.join(o))
