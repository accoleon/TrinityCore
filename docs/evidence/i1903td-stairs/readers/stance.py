"""stance.py PKL...: every change of an Arms Warrior between Battle and Defensive Stance: second after Sentinel of Winter, health, the damage of the next 6 s in percent of its health, what strikes first over 8 percent."""
import pickle,sys,bisect,statistics as st
S={'Defensive Stance':'D','Battle Stance':'B',386208:'D',386164:'B'}
agg={'log':[],'ours':[]}
for f in sys.argv[1:]:
    d=pickle.load(open(f,'rb')); m='Arms'
    if m not in d['pos'] or not d['cr']: continue
    a=d['a']; b=d['b']
    if d['side']=='log': ch=[(t,S[n]) for t,ty,mm,n,i,tg,me in d['casts'] if ty=='cast' and mm==m and n in S]
    else: ch=[(t,S[i]) for t,ty,mm,n,i,ca in d['auras'] if mm==m and i in S and ty=='applybuff']
    ch=[c for c in ch if a<=c[0]<=b]
    # damage events of the member
    mh=max([q[4] for q in d['pos'][m]] or [1])
    tk=[(q[0],q[2],q[4]+q[5],q[7]) for q in d['taken'] if q[1]==m]
    P=[q for q in d['pos'][m]]
    def hp(t):
        i=bisect.bisect_right([q[0] for q in P],t)-1; return 100*P[max(i,0)][3]/P[max(i,0)][4]
    inD=0; last=None; dur=[]
    out=[]; cur=None; 
    for i,(t,s) in enumerate(ch):
        nx=[(q[0]-t,q[1],100*q[2]/mh) for q in tk if 0<=q[0]-t<=6]
        big=[(round(x,1),n,round(v)) for x,n,v in nx if v>=8][:3]
        out.append(f"{t-a:.0f}{s} {hp(t):.0f}% next6 {sum(v for *_,v in nx):.0f}% {big}")
    # share of time and damage in D
    iv=[]; on=None
    for t,s in ch:
        if s=='D' and on is None: on=t
        elif s=='B' and on is not None: iv.append((on,t)); on=None
    if on: iv.append((on,b))
    dm=sum(q[2] for q in tk if a<=q[0]<=b); dd=sum(q[2] for q in tk if any(x<=q[0]<=y for x,y in iv)); T=sum(y-x for x,y in iv)
    big=[q for q in tk if a<=q[0]<=b and q[2]>=.2*mh]; bd=sum(any(x<=q[0]<=y for x,y in iv) for q in big)
    print(f"== {d['name'][-8:]} +{d['level']} D {T:.0f} s of {b-a:.0f} ({T/(b-a):.2f}), stances {len(iv)} mean {T/max(1,len(iv)):.1f} s; damage in D {dd/max(1,dm):.2f}; strikes>=20% {len(big)}, in D {bd}; deaths {[(round(q[0]-a),q[2]) for q in d['deaths'] if q[1]==m]}")
    if '-v' in sys.argv or 1:
        for o in out[:40]: print('    ',o)
