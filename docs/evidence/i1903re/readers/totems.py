"""totems.py PICKLES: Volatile Flames 1309931 per wave of Volatile Totems in the recorded keys (hits and lowest health a hit left, per member) and in the logged +24."""
import pickle,json,sys,os,collections as C
for k in('aa','ab','ac','ad','ba','bb','bc','bd'):
    P=pickle.load(open(f'{sys.argv[1]}/{k}.pkl','rb')); m=P['mem']
    H=[e for e in P['ev'] if (e[2],e[3])==('damage','taken') and e[4].get('spell')==1309931]; W=[]
    for t in sorted({round(e[0]) for e in H}):
        if not W or t-W[-1][0]>25: W.append([t,t])
        else: W[-1][1]=t
    for a,b in W:
        out=[]
        for g in m:
            h=[e for e in H if e[1]==g and a-1<=e[0]<=b+1]
            if h: out.append(f"{m[g][:4]} {len(h)} hits, {sum(e[6] is not None and e[6]>-4950 and k=='bd' and e[0]>2626 for e in h) if m[g]!='Blood' else 0} at the entrance, low {min(100*x[4]['hp']/x[4]['max_hp'] for x in h):.0f}%")
        print(k,a,f'{b-a+1} s |',' | '.join(out))
R=json.load(open(sys.argv[2])); by=C.defaultdict(list)
for r in R['taken']:
    if r[3]==1309931: by[round(r[0],1)].append(r)
for t in sorted(by):
    lo={}
    for x in by[t]:
        if x[6] is not None and x[7]: lo[x[1][:4]]=round(100*x[6]/x[7])
    print('log +24',t,len(by[t]),'hits, mean',round(sum(x[4]+x[5] for x in by[t])/len(by[t])/1000),'k, health after %',lo)
