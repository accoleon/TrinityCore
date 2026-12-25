# what was left of each logged member's planned cooldowns at the second the stage begins (the start of the stretch), by its last cast before and the shortest gap between two of its casts in the run. usage: cdleft.py
import pickle,re,collections as C
from parts import *
refs={r['run']:r for r in pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nm-spirit/work/refs.pkl','rb'))}; K=pickle.load(open('casts.pkl','rb'))
ids=C.defaultdict(set)
for m in re.finditer(r'^burst (?:route|boss) (\S+)/\d+ \+\d+ spec \d+ \| (.*?)  # log',GD,re.M):
    for a in m[2].split(', '):
        a=a.split('@')[0]; ids[m[1]].add(int(a) if a.isdigit() else a)
for route in ('blood','log-23320902','log-23351536','log-24460440','log-24953478'):
    L=log(route,refs)['b'][0]; k=K.get(logrun(route)); out=[]
    if not k: print(route,'no casts'); continue
    by=C.defaultdict(list)
    for t,src,a,ty,*_ in k['casts']:
        if ty=='cast' and src in k['pl'] and (a in ids[route] or a in(32182,2825,80353,390386,264667)): by[src,a].append(t)
    for (src,a),v in by.items():
        v.sort(); g=[q-p for p,q in zip(v,v[1:]) if q-p>25]; last=[t for t in v if t<=L]; nxt=[t for t in v if t>L]
        if g and last and min(g)>=45: out.append((round(max(0,min(g)-(L-last[-1]))),k['pl'][src][0].split('-')[1][:6],k['ab'].get(a,a),f'last {L-last[-1]:.0f} s before, next +{nxt[0]-L:.0f}' if nxt else 'no later'))
    print(route,'start',round(L)); [print('   left',*o) for o in sorted(out,key=lambda z:-z[0])]
