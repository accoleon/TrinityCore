"""eff.py PKL...: every Starvation Effigy 245567 that dies or fights at +24/+20 (before The Hoardmonger): its life, finished casts of Insatiable Hunger 1238801, where it stood from the pack and the tank, who was ordered to it and when, who hit it and when."""
import pickle,sys,collections as C,statistics as st,math
rows=[]
for f in sys.argv[1:]:
    for k in pickle.load(open(f,'rb')).values():
        R=k['rows'];cr={}
        for t,g,d in R['damage.done']:
            if not d['target_entry']:continue
            c=cr.setdefault(d['target_guid'],dict(e=d['target_entry'],a=t,b=t,dead=None,h=[]));c['b']=t;c['h'].append((t,g,d['amount'],d['spell']))
            if d['killed']:c['dead']=t
        B=C.defaultdict(list);Fi=C.defaultdict(list);P={}
        for t,g,d in R.get('timeline.enemy_cast_begin',[]):
            if d.get('spell')==1238801:
                q=d['caster_guid'];B[q].append(t);P[q]=(d.get('caster_x'),d.get('caster_y'))
        for t,g,d in R.get('timeline.enemy_cast',[]):
            if d.get('spell')==1238801:Fi[d['caster_guid']].append(t)
        O=C.defaultdict(list)
        for t,g,d in R.get('controller.order',[]):
            if d.get('target_entry')==245567:O[d.get('target_guid')].append((t,k['members'].get(g),d['kind'],d.get('role'),d['state'],d.get('reason')))
        boss=min([c['a'] for c in cr.values() if c['e']==241812],default=9e9)
        dt=[t for t,_,_ in R.get('death.died',[])]
        cr={int(q.split('-')[-1],16):c for q,c in cr.items()}
        ids=set(B)|{q for q,c in cr.items() if c['e']==245567}
        for q in ids:
            c=cr.get(q);t0=(B[q][0]-2 if B.get(q) else c['a'])
            if t0>boss:continue
            rows.append(dict(p=k['name'],lv=k['level'],q=q,t0=t0,c=c,b=B.get(q,[]),f=Fi.get(q,[]),o=O.get(q,[]),pos=P.get(q),dead=c and c['dead'],late=any(t0-60<t<t0+15 for t in dt),mem=k['members']))
        if not hasattr(sys,'z'):
            sys.z=1;print([d for t,g,d in R.get('timeline.enemy_cast_begin',[]) if d.get('spell')==1238801][:1]);print([d for t,g,d in R['controller.order'] if d.get('target_entry')==245567][:3]);print([d for t,g,d in R.get('timeline.enemy_cast',[])][:1])
pickle.dump(rows,open('/tmp/hc/eff.pkl','wb'))
for lv in(20,24):
    v=[r for r in rows if r['lv']==lv];print('+%d'%lv,len(v),'casts begun',C.Counter(min(len(r['b']),4) for r in v),'casts finished',C.Counter(min(len(r['f']),4) for r in v))
