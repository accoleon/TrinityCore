"""The stretch cut at marks both sides share: the tank passes y=-5400, first blow, the tank stands (within 9 yd of 4517,-5302), first 3 s over 1.5 M/s, creatures alive under 6, under 3, Avatar of Determination's last blow, next pack's first blow, Sentinel of Winter's pull."""
import base,sec,json,math,statistics as st,sys
def marks(S):
    o=S['from'];T=[x for x in S['pos'].get(S['tank'],[]) if x[0]<S['to']];b=sec.series(S);R=sec.seconds(S)
    stand=next((x[0] for x in T if x[0]>o-15 and math.dist(x[1:3],(4517,-5302))<9),None)
    if stand is None: return None
    pas=[x[0] for x in T if x[0]<stand and x[2]<-5400];y=(pas[-1]-o) if pas else None
    d=[r['dmg'] for r in R];hot=next((i for i in range(len(d)-3) if sum(d[i:i+3])/3>1.5e6),None)
    av=[v[1] for u,v in b.items() if S['unit'].get(u,(0,''))[1]=='Avatar of Determination']
    nx=[v[0] for u,v in b.items() if S['unit'].get(u,(0,''))[0] not in(0,) and v[0]>(max(av) if av else o)-25 and v[0]>o+40 and 'Tomb' not in str(S['unit'][u][1]) and 'Totem' not in str(S['unit'][u][1])]
    s=stand-o;f=lambda n:next((i for i in range(int(s)+15,len(R)) if R[i]['n']<n),None)
    return dict(y5400=y,stand=s,hot=hot,under6=f(6),under3=f(3),avatar=max(av)-o if av else None,next=min(nx)-o if nx else None,boss=S['to']-o)
if __name__=='__main__':
    L=json.load(open(base.W+'logs.json'));A={}
    rows=[('log','log'+r,base.log(r)) for r in L]+[(d+('D' if any(t<=S['to'] for t,g in S['dead']) else ''),d+S['label'],S) for d in sys.argv[1:] or('sg','sp') for S in base.keys(d)]
    for k,n,S in rows:
        m=marks(S)
        if not m: print(n,None);continue
        A.setdefault(k,[]).append(m);r=lambda v:'-' if v is None else round(v)
        print(n,' '.join(f"{q}:{r(v)}" for q,v in m.items()))
    print('medians counted from the tank\'s stand')
    for k,v in A.items(): print(k,len(v),{q:round(st.median(x[q]-x['stand'] for x in v if x[q] is not None)) for q in v[0]if any(x[q] is not None for x in v)})
