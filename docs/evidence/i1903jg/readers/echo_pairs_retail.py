import json,collections as C,statistics as st
R=json.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903ja/work/retail.json')); G=[];T=C.defaultdict(lambda:C.defaultdict(list))
for i,r in enumerate(R['runs']):
    U=[x for x in R['units'] if x['run']==i and x['entry']==245146]
    L=[]
    for x in U:
        c=[c[0] for c in x['casts'] if c[1]==1246957 and c[2]=='cast']
        L.append((x['taken'],c))
        for q in x['hits']:
            if q[1]==1246957:
                p=[t for t in c if 0<=q[0]-t+.2<8]
                if p: T[r['level']][round(q[0]-p[-1])].append(q[4])
    for a in range(len(L)):
        for b in range(a+1,len(L)):
            ta,tb=L[a][0],L[b][0]
            if ta[0] is None or tb[0] is None or abs(ta[0]-tb[0])>4 or not L[a][1] or not L[b][1]: continue
            d=(L[a][1][0]-L[b][1][0])%23.1; G.append((r['level'],round(min(d,23.1-d),1),round(L[a][1][0]-ta[0],1),round(L[b][1][0]-tb[0],1)))
print('pairs engaged within 4 s: level, phase gap, first cast after first damage',G)
for l in sorted(T): 
    if l>=18: print(l,{k:(round(st.median(v)/1e3),round(min(v)/1e3),round(max(v)/1e3),len(v)) for k,v in sorted(T[l].items())})
