import json,collections as C
R=json.load(open('ref.json'))
SH={241813:'Gath',241808:'Matr',241809:'Year',241814:'Tend',245855:'SPIR',245567:'Effi',241812:'HOARD'}
fs={};ls={}
for t,s,n,k,sp,am in R['done']:
    if n and t<330: fs.setdefault(k,[t,n]);ls[k]=t
G=sorted((v[0],ls[k],v[1],k) for k,v in fs.items())
for q in range(0,300,15):
    al=C.Counter(SH.get(n,n) for a,b,n,k in G if a<=q<=b)
    d=C.Counter()
    for t,s,n,k,sp,am in R['done']:
        if q<=t<q+15: d[SH.get(n,n)]+=am
    tk=sum(x[4]/(x[7] or 1) for x in R['taken'] if x[1]=='Blood' and q<=x[0]<q+15); ot=sum(x[4]/(x[7] or 1) for x in R['taken'] if x[1]!='Blood' and q<=x[0]<q+15)
    print(q,sum(al.values()),dict(al),'M/s %.2f'%(sum(d.values())/15e6),{k:round(v/1e6,1) for k,v in d.most_common(4)},'tank %.1f oth %.1f'%(tk,ot))
print('spirit',[(round(a),round(b)) for a,b,n,k in G if n==245855],'eff',[(round(a),round(b)) for a,b,n,k in G if n==245567])
