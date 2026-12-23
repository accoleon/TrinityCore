"""quick.py: what lies between two Judgments (or Hammers of Wrath) of the log less than 4.6 s apart"""
import pickle,collections as C
L=pickle.load(open('log.pkl','rb'));ab=L['ab']
cs=[(e['t'],e['abilityGameID']) for e in sorted(L['Casts'],key=lambda e:e['t']) if e['sourceID']==8 and e['type']=='cast']
j=[(t,s) for t,s in cs if s in(275773,1241413)]
B=[(b['t'],b['abilityGameID'],b['type']) for b in L['Buffs'] if b['targetID']==8]
near=C.Counter();allw=C.Counter();n=0;sh=C.Counter()
for (a,x),(b,y) in zip(j,j[1:]):
    mid=[ab[s] for t,s in cs if a<t<b]; k='quick' if b-a<4.6 else 'mid' if b-a<9 else 'long'
    sh[k,mid.count('Holy Shock')]+=1
    if b-a<4.6:
        n+=1; bs={(ab.get(s),y2) for t,s,y2 in B if a-.1<=t<=b and y2 in('applybuff','removebuff')}
        for q in bs: near[q]+=1
        if n<16: print(round(a,1),round(b-a,1),ab[x][:4],ab[y][:4],mid)
print(n,near.most_common(20)); print('Holy Shocks between',dict(sh))
