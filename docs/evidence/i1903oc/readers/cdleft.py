# the logged members' long cooldowns still running as the snow field's first blow falls: last cast before it; the base cooldown is the spell's shortest gap in the whole log, no shorter than 40 s
import pickle,collections as C
from parts import *
c=pickle.load(open('casts.pkl','rb')); refs={r['run']:r for r in pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nm-spirit/work/refs.pkl','rb'))}
for run in (23320902,24460440,23351536,24953478,26968381):
    a=log('blood' if run==26968381 else f'log-{run}',refs)['b'][2]; x=c[run]; print('##',run,round(a))
    for i,(sp,ro) in x['pl'].items():
        T=C.defaultdict(list)
        for t,s,ab,ty,*_ in x['casts']:
            if s==i and ty=='cast': T[ab].append(t)
        o=[]
        for ab,ts in T.items():
            g=[q-p for p,q in zip(ts,ts[1:]) if q-p>3]
            if not g or min(g)<40 or len(ts)>30: continue
            b=[t for t in ts if t<a]
            if b and b[-1]+min(g)>a: o.append((round(b[-1]+min(g)-a),x['ab'].get(ab),ab,round(min(g))))
        print('  ',sp,sorted(o,reverse=True))
