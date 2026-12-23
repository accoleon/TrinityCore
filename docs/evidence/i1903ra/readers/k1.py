import pickle,sys,collections as C
D={'qr':'/home/accoleon/wowmidnight-runtime/evidence/i1903qr/work/p','qf':'/tmp/qw/qf/p'}
for s in('qr','qf'):
  for k in ('aa','ab','ac','ad','ba','bb','bc','bd'):
    P=pickle.load(open(f'{D[s]}/{k}.pkl','rb'))
    for nm,a,b,res,h,i in P['enc']:
        if nm!='Sentinel of Winter': continue
        b=b or 1e9
        kick=C.Counter();hits=C.Counter();dm=C.Counter();casts=C.Counter()
        cost=C.defaultdict(list)
        for e in P['ev']:
            if not a<=e[0]<=b: continue
            p=e[4]
            if e[2]=='controller' and e[3]=='order' and p['kind']=='kick':
                kick[(p.get('target_entry'),p.get('spell_name'),p['state'])]+=1
                if p['state']=='issued' and 'cost' in p: cost[p['spell_name']].append(p['cost'])
            if e[2]=='damage' and e[3]=='taken':
                hits[p.get('spell'),p.get('name') or p.get('spell_name')]+=1;dm[p.get('spell'),p.get('name') or p.get('spell_name')]+=p.get('health_removed',0)/max(1,p.get('max_hp',1))
        L=C.defaultdict(dict)
        for (t,n,st),c in kick.items(): L[(t,n)][st]=c
        print(s,k,round(a),round(b),res,'SHROUD hits',{x:(hits[x],round(dm[x],1)) for x in dm if x[0]==1235829})
        for x,v in L.items(): print('   ',x,v,'cost',[round(c,2) for c in cost[x[1]]][:8])
