import pickle,collections as C
print('LOG hits of 1234734 by spec and hitType, amount/unmitigated')
for r in pickle.load(open('logs.pkl','rb')):
    n=C.Counter();a=C.Counter();ht=C.Counter()
    tid=[i for i,v in r['ab'].items() if v=='Spoiled Supplies']
    for e in r['taken']:
        if e['abilityGameID']==1234734 and e['type']=='damage' and e['targetID'] in r['spec']:
            s=r['spec'][e['targetID']]; n[s]+=1;a[s]+=e.get('amount',0)+e.get('absorbed',0); ht[(s[:5],e['hitType'])]+=1
    arms=[g for g,s in r['spec'].items() if s=='Arms'][0]
    sr=[e['t'] for e in r['cast'] if e['sourceID']==arms and e['type']=='cast' and e['abilityGameID']==23920]
    sup=[e['t'] for e in r['bcast'] if e['abilityGameID']==1234233 and e['type']=='cast']
    # arms hits per set
    rows=[]
    for s in sup:
        h=[round(e['t']-s,1) for e in r['taken'] if e['abilityGameID']==1234734 and e['targetID']==arms and s-1<=e['t']<=s+9]
        c=[round(t-s,1) for t in sr if s-8<=t<=s+8]
        tot=len([1 for e in r['taken'] if e['abilityGameID']==1234734 and s-1<=e['t']<=s+9])
        rows.append((tot,h,c))
    print(r['run'],dict(n),{k:round(v/1e6,1) for k,v in a.items()},dict(ht)); print('    total/arms hit/reflect cast',rows)
print('OURS')
for x in pickle.load(open('hoard.pkl','rb')):
    nm={g:n[:4] for g,n,_ in x['pl']}; n=C.Counter();oc=C.Counter();cast=[];sp=[]
    for t,g,f,ty,d,_,_ in x['ev']:
        if f=='damage' and ty=='taken' and d['spell']==1234734 and t<=x['e']: n[nm[g]]+=1; oc[(nm[g],d['outcome'])]+=1
    sr=[t-d['read_ms'] for t,g,f,ty,d,_,_ in x['ev'] if f=='rotation' and ty.startswith('cast_') and d['spell']==23920 and 'read_ms' in d]
    H=[t for t,g,f,ty,d,_,_ in x['ev'] if nm[g]=='Gelv' and f=='damage' and ty=='taken' and d['spell']==1234734 ]
    ref=C.Counter(d['spell'] for t,g,f,ty,d,_,_ in x['ev'] if nm[g]=='Gelv' and f=='damage' and ty=='done' and d['spell'] in(1234734,))
    print(x['suf'],x['id'],dict(n),{k:v for k,v in oc.items() if k[1]!='normal'},'reflect cast -> arms hits within 6s',[ [round((h-s)/1000,1) for h in H if -3000<=h-s<=7000] for s in sr],dict(ref))
