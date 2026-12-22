# contacts of the reference: spawn positions of its first-gather creatures, who first hit, mates' walks 0-34 s
import pickle,math
pos=pickle.load(open('/tmp/hn/refpos.pkl','rb'));d=pickle.load(open('/tmp/hn/ref.pkl','rb'));R=d['R'];A=d['A'];AB=d['AB']
W={1:'BREW',2:'FERAL',3:'RESTO',4:'ARMS',5:'OUTLAW'}
fh={}
for e in sorted(R['DamageDone/Friendlies']+R['DamageDone/Enemies']+R['Casts/Friendlies'],key=lambda e:e['t']):
    for a,b in(('target','source'),):
        k=(e.get(a+'ID'),e.get(a+'Instance') or 0)
        if A.get(k[0],{}).get('type')=='NPC' and not A[k[0]].get('petOwner') and k not in fh and e['t']<40: fh[k]=(e['t'],W.get(e.get('sourceID'),A.get(e.get('sourceID'),{}).get('name')),AB.get(e['abilityGameID']))
for k,v in sorted(fh.items(),key=lambda z:z[1][0]):
    p=sorted(pos.get(k,{}).items()); q=p[0] if p else None
    print(A[k[0]]['name'],k[1],A[k[0]]['gameID'],round(v[0],1),v[1],v[2],'first pos',q and (round(q[0],1),round(q[1][0]),round(q[1][1])))
for w in (1,2,3,4,5):
    l=None;o=[]
    for t,p in sorted(pos[(w,0)].items()):
        if t>36: break
        if l is None or t-l>=1.5: o.append(f"{t:.0f}:{p[0]:.0f},{p[1]:.0f}"); l=t
    print(W[w],' '.join(o))
for w in (2,3,4,5):
    print(W[w],[(round(e['t'],1),AB.get(e['abilityGameID'])) for e in R['Casts/Friendlies'] if e['sourceID']==w and e['type']=='cast' and 3<e['t']<34][:45])
