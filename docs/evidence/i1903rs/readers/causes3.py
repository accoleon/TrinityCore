"""causes3.py: Arms' lost seconds (off.py) by cause, tank standing and walking: shelter (from its shelter order to its end, and whose shelter: the distance between its spot and the tank's), run back (after a death), prison (a Glacial Tomb order),
escort / guard / focus target order away from the pack, hazard walk, kick, boon, gather (before the stand), rest."""
import pickle,bisect,collections as C,ev,math,sys
from far3 import S,at
from off import packs,owners
sec=pickle.load(open('off.pkl','rb')); keep=[]
for g in('rga','rgb'):
    A=C.Counter(); N=C.Counter(); E=C.defaultdict(list); SH=C.Counter()
    for k in sorted({r[0] for r in sec[g]}):
        P=packs(k); T=[p[0] for p in P]; Sx={'Arms':[],'Blood':[]}; O=[]; RB=[]
        for t,s,n,by,X,Y,z,p in ev.rows(k,"feature='shelter' or type='order' or (feature='steer' and type='leg')"):
            if n=='Group.controller.order' and p.get('kind')=='shelter' and s in Sx:
                if p['state']=='issued': Sx[s].append([t,1e9,p['spot_x'],p['spot_y'],p.get('via'),p.get('path_yd')])
                elif Sx[s] and p['state'] in('landed','expired','cancelled','refused','missed') : Sx[s][-1][1]=min(t,Sx[s][-1][1])
            elif s=='Arms' and n=='Group.controller.order' and p.get('kind')=='target': O.append((t,p))
            elif s=='Arms' and p.get('caller')=='dungeon_run_back': RB.append(t)
        OW=owners(k); OT=[t for t,_ in O]
        for r in sec[g]:
            if r[0]!=k or r[4]<=.05: continue
            t=r[1]; j=min(len(P)-1,bisect.bisect_left(T,t)); stand=bool(P[j][2].get('stand')); w=next((q for q in reversed(Sx['Arms']) if q[0]<=t<=q[1]),None)
            ow=next((c for c in reversed(OW) if c[0]<=t and c[1]>=t),None); i=bisect.bisect_right(OT,t)-1; o=O[i][1] if i>=0 and t-O[i][0]<30 and O[i][1]['state'] in('issued','accepted','fired') else None
            if any(abs(t-q)<4 for q in RB): c='run back'
            elif w:
                b=next((q for q in reversed(Sx['Blood']) if q[0]<=t<=q[1]),None); c='shelter'
                SH['same shelter as tank' if b and math.dist(b[2:4],w[2:4])<12 else 'other shelter than tank' if b else 'tank has no shelter']+=r[4]
            elif ow and ow[2] in('hazard','boon','kick','way','run'): c=ow[2] if ow[2]!='kick' else 'kick '+ow[3]
            elif o and o['target_entry']==246591: c='tomb'
            elif not stand: c='gather'
            elif o: c='order '+o['role']
            else: c='rest'
            if r[7]<12 and c in('rest',): c='rest near'
            A[c]+=r[4]; N[c]+=1; E[c].append((k,round(t),r[7],r[4],r[2],r[6]))
    print('==',g,'lost',round(sum(A.values()),1),[(a,round(b,1)) for a,b in A.most_common()]); print('   shelter',{a:round(b,1) for a,b in SH.items()})
    keep.append(E)
    for c in ('shelter','gather','rest','order focus','order guard','order escort','hazard'):
        e=E[c]; ep=[]
        for x in e:
            if ep and ep[-1][0]==x[0] and x[1]-ep[-1][2]<=3: ep[-1][2]=x[1]; ep[-1][3]+=x[3]; ep[-1][4]=max(ep[-1][4],x[2])
            else: ep.append([x[0],x[1],x[1],x[3],x[2]])
        print('  ',c,len(ep),[(a[0][2:],a[1],a[2]-a[1]+1,round(a[3],1),a[4]) for a in sorted(ep,key=lambda a:-a[3])[:9]])
