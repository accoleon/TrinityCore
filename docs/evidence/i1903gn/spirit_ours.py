"""Ours while a Spirit of Hunger lives: its life, the Effigies, whom each member's single-target casts name. sp_ours.py ours.pkl [LEVEL]"""
import pickle,sys,collections as C,statistics as st
K=pickle.load(open(sys.argv[1],'rb')); lv=int(sys.argv[2]) if len(sys.argv)>2 else 24
ST={'Arms':{163201,280735,281000,12294,7384,1464,5308},'Feral':{22568,441591,5221,441585},'Outlaw':{315341,2098,193315,185763,441776,8676},'Brewmaster':{100780,205523}}
ef=[]; tot=C.defaultdict(C.Counter)
for i,k in K.items():
    if k['level']!=lv: continue
    R=k['rows']; cr={}
    for t,g,d in R['damage.done']:
        e=d['target_entry']
        if not e: continue
        c=cr.setdefault(d['target_guid'],dict(e=e,a=t,b=t,dead=None,by=C.Counter())); c['b']=t; c['by'][k['members'].get(g)]+=d['amount']
        if d['killed']: c['dead']=t
    S=sorted((c for c in cr.values() if c['e']==245855),key=lambda c:c['a'])
    casts=[(t,k['members'][g],d['spell'],d.get('target_entry')) for f in('rotation.cast_verified','rotation.cast_unverified') for t,g,d in R.get(f,[]) if g in k['members']]
    print('==',k['name'],lv)
    for c in S[:3]:
        end=c['dead'] or c['b']; al=C.Counter(); dm=C.Counter()
        for t,g,d in R['damage.done']:
            if c['a']<=t<=min(end,c['a']+34): dm['Spirit' if d['target_entry']==245855 else 'Effigy' if d['target_entry']==245567 else 'x']+=d['amount']
        P=sum(dm.values())
        print(' Spirit first hit %.1f lives %.1f dead %s; 34 s: party %.0fk/s Spirit %.0f%% Effigy %.0f%%'%(c['a'],end-c['a'],bool(c['dead']),P/34e3,100*dm['Spirit']/P,100*dm['Effigy']/P))
        for q in cr.values():
            if q['e']==245567 and c['a']<=q['a']<=end: 
                L=(q['dead'] or q['b'])-q['a']; ef.append(L); print('   Effigy +%.1f lives %.1f dead %s'%(q['a']-c['a'],L,bool(q['dead'])),{s:round(v/1e3) for s,v in q['by'].items()})
        for s in ST:
            q=sorted(x for x in casts if x[1]==s and x[2] in ST[s] and c['a']<=x[0]<=end); cur=None; ln=[]
            for t,_,sp,e in q:
                n='Spirit' if e==245855 else 'Effigy' if e==245567 else str(e); tot[s][n if n in('Spirit','Effigy') else 'other']+=1
                if n!=cur: cur=n; ln.append('%.0f %s'%(t-c['a'],n))
            print('   %-10s'%s,' | '.join(ln)[:260])
for s,c in tot.items(): z=sum(c.values()); print(s,z,{n:'%.0f%%'%(100*v/z) for n,v in c.items()})
print('effigies',len(ef),'median life',st.median(ef))
