"""Damage per global cooldown of the Feral's builders at each enemy count, reference: Rake's bleed and hit, Swipe, Shred by cast; and the raked creatures alive at a cast."""
import pickle,sys,collections as C,statistics as st
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903gn/tree/docs/evidence/i1903gn')
from prio_ref import hp_at
R=pickle.load(open('/tmp/gn/refsall.pkl','rb'))
for x in('26582959','27351116'):
    r=R[x]; p=[q for q,i in r['players'].items() if i['spec'].endswith('Feral')][0]
    ids=C.Counter((ab,r['names'].get(ab)) for t,q,ab,k,am,*_ in r['damage'] if q==p); 
    print(x,[z for z in ids if z[1] in('Rake','Swipe','Shred','Rip','Unseen Swipe','Rampant Ferocity','Ferocious Bite','Ravage')])
    dm=C.defaultdict(C.Counter); ca=C.defaultdict(C.Counter); hit=C.defaultdict(set); act=C.defaultdict(list)
    for t,q,ab,k,am,*_ in r['damage']:
        hit[int(t)].add(k)
        if q==p and ab in(155722,): act[k].append(t)
    b=lambda n:min(4,(n>=2)+(n>=3)+(n>=6)+(n>=10))
    for t,q,ab,k,am,*_ in r['damage']:
        if q==p: dm[b(len(hit[int(t)]))][r['names'].get(ab)]+=am
    raked=C.defaultdict(list); again=0;tot=0
    for t,q,a,n,k,cx,cy in r['casts']:
        if q!=p: continue
        ca[b(len(hit[int(t)]))][n]+=1
        if n in('Rake','Swipe'):
            m=sum(1 for v in act.values() if any(t-3.2<z<=t for z in v)); raked[b(len(hit[int(t)])),n].append(m)
    for z in sorted(dm):
        T=sum(dm[z].values()); print(' bucket',['1','2','3-5','6-9','10+'][z],'share of damage',{n:'%.0f%%'%(100*dm[z][n]/T) for n in('Rake','Swipe','Unseen Swipe','Shred','Rip','Rampant Ferocity','Ferocious Bite','Ravage','Dreadful Wound','Frantic Frenzy','Tear')},'raked alive at a Rake / Swipe',st.median(raked[z,'Rake'] or [0]),st.median(raked[z,'Swipe'] or [0]))
        print('     damage a cast (k): Swipe %.0f Rake %.0f Shred %.0f; casts'%tuple(dm[z][n]/max(1,ca[z][n])/1e3 for n in('Swipe','Rake','Shred')),{n:ca[z][n] for n in('Swipe','Rake','Shred','Ferocious Bite','Ravage','Primal Wrath')},x)
K=pickle.load(open('/tmp/gn/ours.pkl','rb'))
for lv in(24,20):
    dm=C.defaultdict(C.Counter); ca=C.defaultdict(C.Counter); b=lambda n:min(4,(n>=2)+(n>=3)+(n>=6)+(n>=10))
    for k in K.values():
        if k['level']!=lv: continue
        g=[x for x,s in k['members'].items() if s=='Feral'][0]; hit=C.defaultdict(set)
        for t,x,d in k['rows']['damage.done']:
            if d['target_entry']: hit[int(t)].add(d['target_guid'])
        for t,x,d in k['rows']['damage.done']:
            if x==g and d['target_entry']: dm[b(len(hit[int(t)]))][d['spell'] or d['kind']]+=d['amount']
        for t,x,d in k['rows']['rotation.cast_verified']:
            if x==g: ca[b(len(hit[int(t)]))][d['spell']]+=1
    for z in sorted(dm): T=sum(dm[z].values()); print('ours',lv,['1','2','3-5','6-9','10+'][z],[(s,'%.0f%%'%(100*v/T)) for s,v in dm[z].most_common(12)],'casts',[(s,n) for s,n in ca[z].most_common(8)],'per cast Swipe %.0f Rake %.0f Shred %.0f k'%(dm[z][106785]/1e3/max(1,ca[z][106785]),(dm[z][155722]+dm[z][1822])/1e3/max(1,ca[z][1822]),dm[z][5221]/1e3/max(1,ca[z][5221])))
