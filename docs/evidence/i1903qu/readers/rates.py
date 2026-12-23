"""rates.py: damage a creature-second per source entry on the tank and on each other-members-together, before absorbs, logs and ours, scaled to +24 by the level multiplier."""
import sys,pickle,collections as C,json
sys.path.insert(0,'/tmp/qu/docs/evidence/i1903qf/readers'); import mj
want=[250478,241869,241876,241911,241872,241874,245146,245139,245145,245143,245190]
L=pickle.load(open('w/lite.pkl','rb'))
A=C.defaultdict(lambda:[0,0,0,0]) # sec,tank,other,n
SP=C.defaultdict(C.Counter)
for P in mj.load('w/p'):
    s=L['qf'+P['s']]; tank=next(g for g,x in P['mem'].items() if mj.role(x)=='tank')
    k='ours+%d'%P['lv']
    for g,(a,b) in s['life'].items():
        e=s['ent'][g]
        if e in want: A[k,e][0]+=b-a; A[k,e][3]+=1
    for ev in P['ev']:
        d=ev[4]
        if ev[2]=='damage' and ev[3]=='taken' and d.get('source_entry') in want:
            amt=d.get('clean',0) if False else d['damage']+d.get('absorbed',0)
            i=1 if ev[1]==tank else 2
            A[k,d['source_entry']][i]+=amt
            if i==2: SP[k,d['source_entry']][d['spell']]+=amt
for k,e in sorted(A,key=lambda x:(x[1],x[0])):
    v=A[k,e]; print(e,k,'n',v[3],'sec',round(v[0]),'tank',round(v[1]/v[0]),'other',round(v[2]/v[0]), {a:round(b/v[0]) for a,b in SP[k,e].most_common(5)})
