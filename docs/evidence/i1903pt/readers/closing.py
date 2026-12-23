# from the tank's stop after a draw of eight and more, by two seconds: area casts a dealer, creatures a cast, share of the living, distance to the tank, damage; retail beside ours
from plib import *
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903pt/tree/docs/evidence/i1903mw/readers')
_a=sys.argv; sys.argv=['x']; import abil; sys.argv=_a; mpc=abil.mpc
def ref(rid):
    r=mpc.resolve_ref(rid,mpc.WclCache(mpc.runtime_root()/'cache'/'warcraftlogs'))
    pl=r.players();own=r.owner();act,_=r.master();X=C.defaultdict(list);ids={}
    for e in mpc.ref_damage_events(r,0,2400):
        if e['type']!='damage' or e.get('targetID') in pl or e.get('targetID') in own: continue
        o=e['sourceID'] if e['sourceID'] in pl else own.get(e['sourceID'])
        if o in pl: X[pl[o]['spec']].append((r.fs(e['timestamp']),0 if e['abilityGameID']==1 else e['abilityGameID'],e.get('amount',0)+e.get('absorbed',0),0,(e['targetID'],e.get('targetInstance',0)),act.get(e['targetID'],{}).get('gameID',0)));ids[pl[o]['spec']]=o
    ps=r.positions();P={}
    for s,o in ids.items():
        v=ps.get(str(o)) or ps.get(f'{o}.0') or []
        P[s]=[(z[0],z[1],z[2]) for z in v]
    return X,P
def our(k,X):
    P=PR[k[1]]; Y={s:[(x[0],x[1],x[2],0,x[4],x[5]) for x in q['d']] for s,q in X.items()}
    return Y,{s:[((z[0]-m['B'])/1000,z[1],z[2]) for z in m['pos']] for s,m in P['m'].items()}
def lin(v,t,tol=2.5):
    i=bisect.bisect_left(v,(t,))
    c=[v[j] for j in(i-1,i) if 0<=j<len(v) and abs(v[j][0]-t)<=tol]
    if not c: return
    if len(c)==2 and c[1][0]>c[0][0]: f=(t-c[0][0])/(c[1][0]-c[0][0]);return c[0][1]+f*(c[1][1]-c[0][1]),c[0][2]+f*(c[1][2]-c[0][2])
    return c[0][1:]
def stands(X,P,mn):
    tank=next(s for s in X if s in('DeathKnight-Blood','Blood','Brewmaster','Guardian','Protection','Vengeance') or s.endswith(('Blood','Brewmaster','Guardian','Vengeance','Protection')))
    H=C.defaultdict(list)
    for s,d in X.items():
        for x in d: H[x[4]].append((x[0],x[5]))
    U=sorted((min(v)[0],max(v)[0],k,v[0][1]) for k,v in H.items() if len(v)>3)
    g=[];o=[]
    for u in U:
        if g and u[0]-g[-1][0]>12: o.append(g);g=[]
        g.append(u)
    o.append(g)
    for g in o:
        if len(g)<mn or any(u[3] in BOSS for u in g): continue
        b=g[-1][0]
        for t0 in range(int(b)-6,int(b)+15):
            q=[lin(P[tank],t0+i) for i in range(3)]
            if all(q) and all(math.dist(q[i],q[i+1])<2 for i in(0,1)): yield t0,g,tank;break
AREA={'Subtlety':(319175,197835,280720),'Arms':(845,50622,446005),'Elemental':(77478,)}
def main(sides,mn):
  for lab,src in sides:
    T=C.defaultdict(lambda:[0,0,0,0.,0,0,[]]);n=0
    for X,P in src:
        H=C.defaultdict(list)
        for d in X.values():
            for x in d: H[x[4]].append(x[0])
        for v in H.values(): v.sort()
        for t0,g,tank in stands(X,P,mn):
            n+=1
            for s in X:
                a=next((AREA[z] for z in AREA if s.endswith(z)),None)
                if not a: continue
                B=[]
                for x in X[s]:
                    if not t0-8<=x[0]<t0+14: continue
                    b=int((x[0]-t0+100)//2)*2-100
                    T[s[-8:],b][5]+=x[2]
                    if x[1] in a:
                        if B and B[-1][0]==x[1] and x[0]-B[-1][1]<.06: B[-1][2].add(x[4])
                        else: B.append([x[1],x[0],{x[4]}])
                for sp,t,h in B:
                    al=set(h)
                    for c,v in H.items():
                        if v[0]<=t<=v[-1]:
                            i=bisect.bisect_left(v,t+.0001)
                            if t-v[i-1]<4 and i<len(v) and v[i]-t<4: al.add(c)
                    z=T[s[-8:],int((t-t0+100)//2)*2-100];z[0]+=1;z[1]+=len(h);z[2]+=len(al);z[3]+=len(h)/len(al)
                for b in range(-8,14,2):
                    p,q=lin(P[s],t0+b+1),lin(P[tank],t0+b+1);z=T[s[-8:],b];z[4]+=1
                    if p and q: z[6].append(math.dist(p,q))
    print('==',lab,n,'stands')
    for (s,b),z in sorted(T.items()):
        if z[4]: print(f"  {s} {b:+3d} s: area casts {z[0]/z[4]:.2f}  creatures {z[1]/max(1,z[0]):4.1f} of {z[2]/max(1,z[0]):4.1f}  share {z[3]/max(1,z[0]):.2f}  yd to tank {S.median(z[6]) if z[6] else -1:5.1f}  k/s {z[5]/2000/z[4]:5.0f}")
if __name__=='__main__':
  R=[]
  for rid in sys.argv[2].split(','):
    try: R.append((rid,[ref(rid)]))
    except Exception as e: print(rid,repr(e)[:150])
  main([(a,b) for a,b in R[:2]]+[('logs',[b[0] for _,b in R]),('ours',[our(k,X) for k,X in D['ours'].items()])],int(sys.argv[1]))
