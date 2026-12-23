# every ward (Rumbling Ward 1296518) of the three sets: how long it stood; deaths while one stood past its first renewal; the dealers' damage then
import pickle,collections as C,statistics as S
def windows(ts):
    ts=sorted(set(ts)); w=[]
    for t in ts:
        if w and t-w[-1][1]<4.5: w[-1][1]=t
        else: w.append([t-2.,t])
    return w
tot=C.defaultdict(list); dl=C.Counter(); nd=C.Counter(); need=C.defaultdict(list)
for s in('qr','qz','rg'):
  for k in('aa','ab','ac','ad','ba','bb','bc','bd'):
    P=pickle.load(open(f'{s}/{k}.pkl','rb')); mem=P['mem']; EV=P['ev']; lv='+20' if k[0]=='a' else '+24'; hp=16.7e6 if lv=='+20' else 24.46e6
    by=C.defaultdict(list)
    for e in EV:
        if e[2]=='damage' and e[3]=='taken' and e[4].get('spell')==1296519: by[e[4]['source_guid']].append(e[0])
    W=[w for v in by.values() for w in windows(v)]
    tot[s,lv]+=[b-a for a,b in W]
    for e in EV:
        if e[2]=='death' and e[3]=='died' and e[1] in mem:
            q=[w for w in W if w[0]<=e[0]<=w[1]+1]
            if q: nd[lv,'first 18 s' if all(e[0]-a<=18.4 for a,b in q) else 'after a renewal']+=1
    for a,b in W:
        if b-a<19: continue
        d=sum(e[4]['amount'] for e in EV if e[2]=='damage' and e[3]=='done' and a+9<=e[0]<a+18.4)/9.4
        need[lv].append((d,.2*hp/9.4))
for k,v in sorted(tot.items()): print(*k,len(v),'wards, seconds stood: median %.0f, over 19 s %d, longest %.0f; together %.0f s'%(S.median(v),sum(x>19 for x in v),max(v),sum(v)))
print('deaths while a ward stood',dict(nd))
for lv,v in need.items(): print(lv,'wards that were renewed standing',len(v),'the whole shield in the last 9.4 s before the renewal needs %.0fk a second; the party dealt (health only) median %.0fk; enough in %d'%(v[0][1]/1e3,S.median(x[0] for x in v)/1e3,sum(x[0]>=x[1] for x in v)))
