import pickle,collections as C,statistics as st
R=pickle.load(open('/tmp/gn/refs.pkl','rb'))
for x,r in R.items():
    for p,i in r['players'].items():
        if not i['spec'].endswith('Arms'): continue
        cs=[(t,n,a) for t,q,a,n,*_ in r['casts'] if q==p]
        bs=[t for t,n,a in cs if n=='Bladestorm']; ms=[t for t,n,a in cs if n=='Mortal Strike']
        ins=[t for t in ms if any(b<t<b+6 for b in bs)]
        ids=C.Counter((n,a) for t,n,a in cs if n in('Mortal Strike','Execute','Bladestorm'))
        # how many bladestorm channel secs: gap till next gcd ability
        fol=[min((t for t,n,a in cs if t>b+.1 and n in('Cleave','Execute','Overpower','Colossus Smash')),default=b)-b for b in bs]
        out=[t for t in ms if t not in ins]; dms=[b-a for a,b in zip(out,out[1:]) if b-a<12]
        print(x,'MS',len(ms),'inside 6 s of Bladestorm',len(ins),'per bladestorm %.1f'%(len(ins)/max(1,len(bs))),'next other gcd after bladestorm %.1f'%st.median(fol),'interval outside median %.1f p10 %.1f'%(st.median(dms),sorted(dms)[len(dms)//10]),dict(ids))
K=pickle.load(open('/tmp/gn/ours.pkl','rb'))
for i,k in K.items():
    if k['level']!=24: continue
    g=[x for x,s in k['members'].items() if s=='Arms'][0]
    ms=sorted(t for f in('rotation.cast_verified','rotation.cast_unverified') for t,x,d in k['rows'].get(f,[]) if x==g and d['spell']==12294)
    dm=C.Counter(int(t*2) for t,x,d in k['rows']['damage.done'] if x==g and d['spell']==12294)
    d=[b-a for a,b in zip(ms,ms[1:]) if b-a<12]
    rf=C.Counter(d['result'] for t,x,d in k['rows'].get('rotation.cast_refused',[]) if x==g and d['spell']=='12294')
    print(k['name'],'MS casts',len(ms),'half-seconds with MS damage',len(dm),'interval',round(st.median(d),1) if d else None,sorted(round(z,1) for z in d)[:4],dict(rf))
