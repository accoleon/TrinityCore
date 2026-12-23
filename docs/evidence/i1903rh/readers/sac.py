import pickle,collections
X=pickle.load(open('norm.pkl','rb')); O=pickle.load(open('ref24.pkl','rb'))
from plan import role
from norm import bell
from q1b import gains
for q in X:
    g=[(t,m if q['src']=='log' else role(m)) for t,m,_ in gains(q)]; B=bell(q)
    s=[(round(c['t'],1),c['tg']) for c in q['cast'] if c['s']==6940]
    if q['src']!='log': s=sorted({(round(t,1),role(d.get('target'))) for t,n,fe,ty,d in q['raw']['ev'] if d.get('spell')==6940 and (fe,ty) in(('rotation','external_cast'),('rotation','cast_verified')) and d.get('target')})
    out=[]
    for t,m in s:
        nb=min([b-t for b in B if b>t-1] or [99]); out.append(f"{t}:{m} bellow in {nb:.0f}, {m} soaks within 12s {sum(1 for x in g if x[1]==m and t<=x[0]<=t+12)}")
    print(q['id'],out)
