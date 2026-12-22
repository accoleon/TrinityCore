import pickle,collections,statistics as st
md=st.median
BASE={'Warrior':1099296,'Rogue':1050258,'Shaman':1146948,'Druid':1198916,'Monk':1464870}
def norm_ref():
    out,meta=pickle.load(open('ref_feast.pkl','rb')); R=[]
    mx=collections.defaultdict(int)
    for r in out:
        for e in r['dmg']: mx[(r['run'],r['p'])]=max(mx[(r['run'],r['p'])],e.get('maxHitPoints') or 0)
    for r in out:
        t0=r['t0']-300; M=mx[(r['run'],r['p'])] or 1
        W=[e for e in r['dmg'] if t0<=e['timestamp']<=t0+5300]
        f=[e for e in W if e.get('abilityGameID')==1238725]; o=[e for e in W if e.get('abilityGameID')!=1238725]
        T=lambda L:sum(e.get('amount',0)+e.get('absorbed',0)+(e.get('overkill') or 0) for e in L)
        A=lambda L:sum(e.get('absorbed',0) for e in L); G=lambda L:sum(e.get('amount',0) for e in L)
        hp=[e for e in W if e.get('hitPoints') is not None]
        s=collections.Counter()
        for e in o: s[e.get('abilityGameID')]+=e.get('amount',0)/M
        R.append(dict(run=r['run'],lv=r['lv'],ts=r['ts'],spec=r['spec'],role=r['role'],M=M,n=len(f),raw=T(f)/M,abs=A(f)/M,rem=G(f)/M,unm=sum(e.get('unmitigatedAmount',0) for e in f)/M,
          orem=G(o)/M,oabs=A(o)/M,src=s,hp0=(hp[0]['hitPoints']+hp[0].get('amount',0))/M if hp else None,min=min((e['hitPoints'] for e in hp),default=0)/M if hp else None,end=hp[-1]['hitPoints']/M if hp else None,
          mr=min((e['maxHitPoints'] for e in hp if e.get('maxHitPoints')),default=M)/M,heal=sum(e.get('amount',0) for e in r['heal'] if e['type']=='heal' and t0<=e['timestamp']<=t0+5300)/M,r=r))
    return R,meta
def norm_ours():
    R=[]
    for r in pickle.load(open('ours_feast.pkl','rb')):
        t0=r['t0']-300; M=BASE[r['cls']]
        W=[(t,p,x,y) for t,p,x,y in r['dmg'] if t0<=t<=t0+5300]
        f=[p for t,p,x,y in W if p['spell']==1238725]; o=[p for t,p,x,y in W if p['spell']!=1238725]
        H=[p for t,p,x,y in W if p['max_hp']>10000]
        if not W: continue
        s=collections.Counter()
        for p in o: s[(p['source_entry'],p['spell'])]+=p['health_removed']/M
        R.append(dict(**{k:r[k] for k in('set','run','party','cls','t0','g','sg')},n=len(f),miss=sum(p['outcome']=='miss' for p in f),raw=sum(p['original'] for p in f)/M,abs=sum(p['absorbed'] for p in f)/M,rem=sum(p['health_removed'] for p in f)/M,
          orem=sum(p['health_removed'] for p in o)/M,oabs=sum(p['absorbed'] for p in o)/M,src=s,hp0=(H[0]['hp']+H[0]['health_removed'])/M if H else None,min=min((p['hp'] for p in H),default=0)/M,end=H[-1]['hp']/M if H else None,
          mr=min((p['max_hp'] for p in H),default=M)/M,heal=sum(h[1] for h in r['heal'] if t0<=h[0]<=t0+5300)/M,dead=any(p['killed'] for t,p,x,y in W),kill=[(p['source_entry'],p['spell']) for t,p,x,y in W if p['killed']],r=r))
    return R
def show(L,lab):
    f=lambda k,q=.5:(lambda v:round(v[min(len(v)-1,int(len(v)*q))],2) if v else None)(sorted(x[k] for x in L if x[k] is not None))
    print(f"{lab:24} n {len(L):4} ticks {f('n')} raw {f('raw')} abs {f('abs')} (mean {round(sum(x['abs'] for x in L)/len(L),2)}) Feast loss {f('rem')} other loss {f('orem')} (mean {round(sum(x['orem'] for x in L)/len(L),2)} p90 {f('orem',.9)}) healed {f('heal')} (mean {round(sum(x['heal'] for x in L)/len(L),2)}) hp0 {f('hp0')} (p10 {f('hp0',.1)}) min {f('min')} (p10 {f('min',.1)}) maxhp {f('mr')} dead {round(sum(x.get('dead',0) for x in L)/len(L),3)}")
if __name__=='__main__':
    R,meta=norm_ref(); O=norm_ours()
    print('ours casts',len({(x['set'],x['run'],x['party'],x['sg'],x['t0']) for x in O}))
    for s in sorted({x['spec'] for x in R if x['run']=='26582959'}): show([x for x in R if x['run']=='26582959' and x['spec']==s],'ref24 '+s)
    show([x for x in R if x['role']!='tank' and x['run']=='26582959'],'ref24 non-tank all')
    show([x for x in R if x['role']!='tank' and x['run']=='26582959' and x['ts']<50],'ref24 non-tank gather1')
    for lv in (25,23,22,21,20,19,18): show([x for x in R if x['role']!='tank' and x['lv']==lv],f'ref{lv} non-tank')
    for c in BASE: show([x for x in O if x['cls']==c],'ours '+c)
    show([x for x in O if x['cls']!='Monk'],'ours non-tank')
    k=collections.Counter(); 
    for x in O:
        if x['cls']!='Monk':
            for z in x['kill']: k[z]+=1
    print('killers in Feast windows',k.most_common(12))
    for lab,L in(('ours',[x for x in O if x['cls']!='Monk']),('ref24',[x for x in R if x['role']!='tank' and x['run']=='26582959'])):
        s=collections.Counter()
        for x in L: s.update(x['src'])
        print(lab,[(a,round(b/len(L),3)) for a,b in s.most_common(12)])
    print('unreduced ours by ticks',collections.Counter(x['n'] for x in O if x['cls']!='Monk'))
    for x in R:
        if x['run']=='26582959': print(round(x['ts'],1),x['spec'],{k:round(x[k],2) for k in('n','raw','abs','rem','orem','heal','hp0','min','end','mr')},[c for c in x['r']['casts'] if c[2] not in (1,)][:40])
