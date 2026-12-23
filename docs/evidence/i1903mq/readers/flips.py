"""flips.py DB:RUN: turns between a Spirit of Hunger and its effigies while the one left still lives: the rule that made each, from what the plan's instant shows."""
import sys,sqlite3,json,collections as C,statistics as S
sys.path.insert(0,__import__('os').path.join(__import__('os').path.dirname(__import__('os').path.abspath(__file__)),'../../i1903mp/readers')); from orders import load
for a in sys.argv[1:]:
    path,runs=a.split(':'); db=sqlite3.connect(f'file:{path}?immutable=1',uri=True); n,O=load(a)
    pe=C.defaultdict(list)
    for r,t,p in db.execute(f"select run_id,t,payload from event where run_id in ({runs}) and feature='controller' and type='priority_enemy'"):
        q=json.loads(p); pe[r,q['party']].append((t,q['guid'],q['entry'],q['stack']))
    re=sum(1 for v in pe.values() for x,y in zip(v,v[1:]) if x[1]==y[1]); print(n,'priority_enemy rows',sum(map(len,pe.values())),'the same creature chosen again',re, 'Spirit rows',sum(x[2]==245855 for v in pe.values() for x in v))
    # intervals without a priority enemy are invisible; a new row for the same guid ends one
    seq=C.defaultdict(list)
    for o in O: seq[o['run'],o['party'],o['bot']].append(o)
    inst=C.defaultdict(list)
    for k,v in seq.items():
        v.sort(key=lambda o:o['t0'])
        for x,y in zip(v,v[1:]):
            if x['end'] and 0<=y['t0']-x['end']<=100 and x['reason'] in('other_order','no_outcome') and x['guid']!=y['guid']: inst[k[0],k[1],y['t0']//60].append((k[2],x,y))
    c=C.Counter(); dur=C.defaultdict(list)
    nd={k:len([1 for q in seq if q[:2]==k]) for k in {q[:2] for q in seq}}
    for k,v in inst.items():
        se=[z for z in v if z[1]['entry']==245855 and z[2]['entry']==245567]; es=[z for z in v if z[1]['entry']==245567 and z[2]['entry']==245855]; ee=[z for z in v if z[1]['entry']==z[2]['entry']==245567]
        rows=[t for t,g,e,s in pe[k[0],k[1]] if abs(t-(k[2]*60+30))<200 and e==245855]
        for nm,w in(('Spirit>Effigy',se),('Effigy>Spirit',es),('Effigy>Effigy',ee)):
            if w:
                c[nm,min(len(w),3),'priority chosen now' if rows else '']+=len(w); dur[nm,min(len(w),3)]+=[(z[1]['end']-z[1]['t0'])/1000 for z in w]
    for k,x in c.most_common(): print('  ',x,*k)
    for k,x in dur.items(): print('   held before',k,'median %.1f p90 %.1f'%(S.median(x),sorted(x)[int(.9*len(x))]))
