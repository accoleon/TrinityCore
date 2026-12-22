"""quake_targets.py RETAIL.json: who Earthquake 1247366 lands on: landings with the tank among exactly two hit, players hit by two landings in a row, fights with five living players in the pool"""
import json,sys,collections as C
R=json.load(open(sys.argv[1])); n=t2=rep=pairs=0; three=0; seq=[]; rows=C.Counter()
for x in R['units']:
    if x['entry']!=244889: continue
    r=R['runs'][x['run']]; L=[]
    for h in sorted(x['hits']):
        if h[1]!=1247366: continue
        if L and h[0]-L[-1][0]<1: L[-1][1].add(h[3])
        else: L.append([h[0],{h[3]}])
    pool={g for _,H in L for g in H}
    for i,(t,H) in enumerate(L):
        n+=1; rows[len(H)]+=1
        if len(H)==2:
            t2+=r['tank'] in H
            if i and len(L[i-1][1])==2 and t-L[i-1][0]<18: pairs+=1; k=len(H&L[i-1][1]); rep+=k; seq.append(k)
print('landings',n,'players',sorted(rows.items()),'tank among two',t2,'| two landings in a row',pairs,'members in both',sorted(C.Counter(seq).items()))
