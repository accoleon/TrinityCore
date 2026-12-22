"""waves.py PKL...: per +24 party the first Spirit of Hunger's fight: when it joins (seconds of the key), the other creatures alive then (Effigies not counted), its life, the party's damage, single-target and area damage on it (M a second), Effigies cast beside it, finished casts, those with a second one, deaths from 60 s before it to 15 s after it."""
import pickle,statistics as st,collections as C,sys,os
import contextlib,io
A=sys.argv[1:];sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from life import show
for f in A:
    out=[]
    for p in pickle.load(open(f,'rb')).values():
        if p['level']!=24:continue
        R=p['rows'];cr={};dm=[]
        for t,g,d in R['damage.done']:
            if not d['target_entry']:continue
            c=cr.setdefault(d['target_guid'],dict(e=d['target_entry'],a=t,b=t,dead=None));c['b']=t
            if d['killed']:c['dead']=t
            dm.append((t,p['members'].get(g),d['spell'] or d['kind'],d['target_guid'],d['amount']))
        sp=[k for k,c in cr.items() if c['e']==245855]
        if not sp:print('  ',p['name'],'no Spirit fought');continue
        k=min(sp,key=lambda k:cr[k]['a']);S=cr[k];a=S['a'];e=S['dead'] or S['b']
        j=min([t for t,g,d in R.get('pull.engaged',[]) if d['entry']==245855] or [a])
        ot=sum(1 for q,c in cr.items() if q!=k and c['e']!=245567 and c['a']<=j+10 and (c['dead'] or c['b'])>=j)
        b=C.Counter(d['caster_guid'] for t,g,d in R.get('timeline.enemy_cast',[]) if d.get('spell')==1238801 and a-5<=t<=e+20)
        seen={d['caster_guid'] for t,g,d in R.get('timeline.enemy_cast_begin',[]) if d.get('spell')==1238801 and a-5<=t<=e+20}
        r=None
        if S['dead']:
            with contextlib.redirect_stdout(io.StringIO()):r=show('',S,dm,cr,k)
        out.append(dict(p=p['name'],join=j,others=ot,life=e-a if S['dead'] else None,party=r and r['party'],one=r and r['one'],area=r and r['area'],effigies=len(seen),two=sum(v>=2 for v in b.values()),finished=sum(b.values()),deaths=sum(1 for t,_,_ in R.get('death.died',[]) if a-60<=t<=e+15)))
    print('==',os.path.basename(f))
    for r in out:print('  ',{k:(round(v,2) if isinstance(v,float) else v) for k,v in r.items()})
    m=lambda k:[r[k] for r in out if r[k] is not None]; md=lambda k:st.median(m(k)) if m(k) else -1
    print('   median: joins %.0f s, others %.1f, life %.1f s, party %.2f, on it one %.2f + area %.2f | worst life %.0f | Effigies %d, second cast %d (%.2f a stand), deaths %d, %d stands'%(md('join'),md('others'),md('life'),md('party'),md('one'),md('area'),max(m('life') or [-1]),sum(m('effigies')),sum(m('two')),sum(m('two'))/len(out),sum(m('deaths')),len(out)))
