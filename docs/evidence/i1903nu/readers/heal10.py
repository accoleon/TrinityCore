import pickle,collections as C,statistics as st,math
P=[x for x in pickle.load(open('hoard.pkl','rb')) if x['suf'][0]=='b']
out=[]
for x in P:
    h=[g for g,n,_ in x['pl'] if n.startswith('Brae')][0]
    S=[];kb={}
    for t,g,f,ty,d,_,_ in x['ev']:
        if f=='damage' and ty=='taken' and d['spell'] in(1235125,1234681) and d['kind']!='periodic' and t<=x['e'] and (not S or t-S[-1]>5000): S.append(t)
    died=[(t,g) for t,g,f,ty,d,_,_ in x['ev'] if f=='death' and ty=='died']
    for s in S:
        if any(g==h and s-60e3<t<s+10e3 for t,g in died): continue
        hc=C.Counter();amt=0;over=0;allh=0;pos=[]
        for t,g,f,ty,d,px,py in x['ev']:
            if not s<=t<=s+10000: continue
            if g==h and f=='rotation' and ty in('cast_verified','cast_unverified'): hc[d['spell'] in(19750,82326,85673,20473,85222,633)]+=1
            if g==h and f=='heal' and ty=='done': amt+=d['effective']/d['target_max_hp'] ; over+=d['overheal']/d['target_max_hp']
            elif f=='heal' and ty=='done' and d.get('target_guid','').startswith('Player'): allh+=d['effective']/d['target_max_hp']
            if g==h and px: pos.append((t,px,py))
        mv=0
        for (a,ax,ay),(b,bx,by) in zip(pos,pos[1:]):
            dd=math.hypot(ax-bx,ay-by)
            if b-a<3000 and dd>.6: mv+=(b-a)/1000
        dead=[nm for nm in [ (round((t-s)/1000,1)) for t,g in died if s-1<=t<=s+11000]]
        out.append((hc[True],hc[False],amt,over,mv)); print(x['suf'],x['id'],round((s-x['o'])/1000),'heal casts',hc[True],'other',hc[False],f"healer eff {amt*100:.0f}% over {over*100:.0f}% others {allh*100:.0f}% moving {mv:.1f}s",dead)
for i,n in enumerate(('heal casts','other casts','eff','over','moving s')): print(n,round(st.median(o[i] for o in out),2))
print('LOG')
L=pickle.load(open('logs.pkl','rb'))
for r in L:
    hh=[g for g,s in r['spec'].items() if s in('Holy','Restoration')][0]
    mx={}
    for k in('cast','heal'):
        for e in r[k]:
            if e.get('maxHitPoints'):
                g=e['sourceID'] if e['resourceActor']==1 else e.get('targetID'); mx[g]=e['maxHitPoints']
    ab=r['ab']
    for b in [e['t'] for e in r['bcast'] if e['abilityGameID'] in(1235125,1234681) and e['type']=='cast']:
        c=[e for e in r['cast'] if e['sourceID']==hh and e['type']=='cast' and b<=e['t']<=b+10]
        hs=[e for e in c if e.get('targetID',-1) in r['spec']]
        a=sum(e['amount']/mx.get(e['targetID'],1e6) for e in r['heal'] if e['sourceID']==hh and e['type']=='heal' and b<=e['t']<=b+10 and e['targetID'] in r['spec'])
        ot=sum(e['amount']/mx.get(e['targetID'],1e6) for e in r['heal'] if e['sourceID']!=hh and e['type']=='heal' and b<=e['t']<=b+10 and e['targetID'] in r['spec'])
        print(r['run'],r['spec'][hh],round(b),'casts at members',len(hs),'all',len(c),f"healer eff {a*100:.0f}% others {ot*100:.0f}%")
