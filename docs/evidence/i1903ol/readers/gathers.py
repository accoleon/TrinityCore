# every gather of a logged tank at +18 and up: how it comes to its stop, and how the pack closes on it
import pickle,glob,math,bisect,sys,statistics as S,collections as C
GUARD=('Brewm','Blood','Vengeance','Guardian','Protection')
CTRL={108199:'grip',49576:'grip',383269:'limb',202138:'chains',116844:'ring of peace',119381:'leg sweep',102793:'vortex',99:'roar',132469:'typhoon',192058:'capacitor',179057:'chaos nova',207684:'sigil fear',51490:'thunderstorm',46968:'shockwave',30283:'shadowfury',157981:'blast wave',449700:'gravity lapse',205369:'mind bomb',8122:'scream',115750:'blinding light',207167:'blinding sleet',1234195:'void nova'}
def load(f):
    D=pickle.load(open(f,'rb')); pl,ow,ev=D['pl'],D['ow'],D['ev']
    tank=next((g for g in pl if any(k in pl[g]['spec'] for k in GUARD)),None)
    P=C.defaultdict(list); beg={}; end={}
    for e in ev:
        t,typ,who,ty,s,g,nm,ab,x,y,res,a,ti,si=e
        if x is not None and a is not None:
            k=a if a in pl else (a,ti if a==g else si); P[k].append((t,x/100,y/100))
        if ty=='damage':
            if typ=='DamageDone' and who=='Friendlies' and g not in pl and g not in ow: beg.setdefault((g,ti),t); end[g,ti]=t
            if typ=='DamageTaken' and who=='Friendlies' and s not in pl and s not in ow and g in pl: beg.setdefault((s,si),t); end[s,si]=max(end.get((s,si),0),t)
    dead={(e[5],e[12]):e[0] for e in ev if e[1]=='Deaths' and e[2]=='Enemies'}
    for v in P.values(): v.sort()
    return D,tank,P,beg,end,dead
def at(v,I,t,w):
    i=bisect.bisect(I,t)-1
    if i>=0 and i+1<len(v) and v[i+1][0]-v[i][0]<=w:
        a,b=v[i],v[i+1]; f=(t-a[0])/max(1e-6,b[0]-a[0]); return a[1]+f*(b[1]-a[1]),a[2]+f*(b[2]-a[2])
    if i>=0 and t-v[i][0]<=w: return v[i][1:]
    return None
def gathers(rid):
    D,tank,P,beg,end,dead=load(f'log-{rid}.pkl'); T=P[tank]; I=[p[0] for p in T]; IX={k:[p[0] for p in v] for k,v in P.items()}
    act=D['act']; ev=D['ev']; o=[]
    tp=lambda t:at(T,I,t,3)
    grid=[x/2 for x in range(10,int(I[-1])*2)]; pos={t:tp(t) for t in grid}
    last=-99
    for t in grid:
        if t-last<8 or not pos[t]: continue
        A=[pos.get(t+k/2) for k in range(0,11)]
        if None in A or max(math.dist(a,A[0]) for a in A)>9: continue
        B=[pos.get(t-k/2) for k in range(0,21)]
        if None in B[:9]: continue
        B=[b for b in B if b]
        run=sum(math.dist(a,b) for a,b in zip(B,B[1:]))
        if run<40 or math.dist(B[0],B[1])+math.dist(B[1],B[2])<3: continue     # it ran, and until now
        pack=[k for k in beg if beg[k]<=t+1 and beg[k]>t-60 and dead.get(k,end[k])>t+1]
        if len(pack)<6: continue
        last=t; F=A[0]
        fin=pos.get(t+3) or F
        def near(u,R=8):
            n=m=0
            for k in pack:
                if dead.get(k,1e9)<u: continue
                q=at(P[k],IX[k],u,3) if k in P else None
                m+=1; h=pos.get(round(u*2)/2)
                n+=bool(q and h and math.dist(q,h)<=R)
            return n,m
        arr=next((s/2 for s in range(-6,31) if (lambda r:r[1] and r[0]>=.8*r[1])(near(t+s/2))),None)
        # turn: the last bend of more than 100 degrees between two runs of 5 yd and more within 1.5 s each, in the last 10 s
        turn=None
        for s in range(2,21):
            u=t-s/2; a,b,c=pos.get(u-1.5),pos.get(u),pos.get(u+1.5)
            if not(a and b and c): continue
            v=(b[0]-a[0],b[1]-a[1]); w=(c[0]-b[0],c[1]-b[1]); lv,lw=math.hypot(*v),math.hypot(*w)
            if lv<5 or lw<5: continue
            ang=math.degrees(math.acos(max(-1,min(1,(v[0]*w[0]+v[1]*w[1])/lv/lw))))
            if ang>100: turn=(u,ang); break
        tl=None
        def trail(u):
            h=pos.get(round(u*2)/2); q=[at(P[k],IX[k],u,4) for k in pack if k in P]; q=[x for x in q if x]
            if not h or not q: return None
            d=[math.dist(x,h) for x in q]; f=[x for x in q if math.dist(x,h)>8]
            cen=(S.mean(x[0] for x in f),S.mean(x[1] for x in f)) if f else h
            return S.median(d),max(d),cen,h,len(q)
        k0=trail(t-4) ; k1=trail(t)
        if turn:
            back=math.dist(pos[turn[0]],fin); r=trail(turn[0]); 
            if r and r[2]!=r[3]:
                a=(fin[0]-r[3][0],fin[1]-r[3][1]); b=(r[2][0]-r[3][0],r[2][1]-r[3][1]); n=math.hypot(*a)*math.hypot(*b)
                tl=dict(before=t-turn[0],back=back,toward=math.degrees(math.acos(max(-1,min(1,(a[0]*b[0]+a[1]*b[1])/max(n,1e-6))))),gap=r[0],far=r[1])
        sp=lambda a,b:sum(math.dist(pos[t+x/2],pos[t+x/2+.5]) for x in range(int(a*2),int(b*2)) if pos.get(t+x/2) and pos.get(t+x/2+.5))/(b-a)
        ct=sorted({CTRL[e[7]] for e in ev if e[1]=='Casts' and e[3]=='cast' and e[7] in CTRL and t-4<=e[0]<=t+4 and e[4] in D['pl']})
        # the tank's melee hits taken in its back is not in a log; how far the pack closes by itself: the median gap 4 s before and at the stop
        o.append(dict(rid=rid,t=t,n=len(pack),arr=arr,near0=near(t)[0]/near(t)[1],turn=tl,v4=sp(-8,-4),v2=sp(-2,0),v42=sp(-4,-2),gap4=k0 and k0[0],gap0=k1 and k1[0],far0=k1 and k1[1],ctrl=ct,first=not o,spec=D['pl'][tank]['spec']))
    return o
if __name__=='__main__':
    from multiprocessing import Pool
    R=[g for l in Pool(12).map(gathers,sorted(f[4:-4] for f in glob.glob('log-*.pkl'))) for g in l]
    pickle.dump(R,open('gathers.pkl','wb'))
    f=lambda x,d=0:'-' if x is None else f'{x:.{d}f}'
    for g in R:
        k=g['turn']
        print(g['rid'],g['spec'][:5],f"stop {g['t']:6.1f} pack {g['n']:2d} arrives {f(g['arr'],1):>5s} near at stop {g['near0']:.2f} | gap 4 s before {f(g['gap4'])} at stop {f(g['gap0'])} far {f(g['far0'])} | speed {g['v4']:.1f} {g['v42']:.1f} {g['v2']:.1f} |",f"turns {k['before']:.1f} s before, {k['back']:.0f} yd back, {k['toward']:.0f} deg off the trailing, gap {k['gap']:.0f} far {k['far']:.0f}" if k else 'no turn','|',','.join(g['ctrl']))
    q=lambda v:[round(x,1) for x in S.quantiles(v,n=4)] if len(v)>1 else v
    for nm,G in(('all',R),('first of each log',[g for g in R if g['first']]),('turn toward pack (<=75 deg, back>=8)',[g for g in R if g['turn'] and g['turn']['back']>=8 and g['turn']['toward']<=75]),('others',[g for g in R if not(g['turn'] and g['turn']['back']>=8 and g['turn']['toward']<=75)])):
        a=[g['arr'] if g['arr'] is not None else 15.5 for g in G]
        print(nm,len(G),'arrive 0.8 after stop',q(a),'near at stop',q([g['near0'] for g in G]),'gap at stop',q([g['gap0'] for g in G if g['gap0'] is not None]),'gap 4 s before',q([g['gap4'] for g in G if g['gap4'] is not None]),'slowed last 2 s (<0.7 of -8..-4)',sum(g['v2']<.7*g['v4'] for g in G),'control',sum(bool(g['ctrl']) for g in G),'by 4 s',sum(x<=4 for x in a))
    tt=[g['turn'] for g in R if g['turn'] and g['turn']['back']>=8 and g['turn']['toward']<=75]
    if tt: print('turns: back yd',q([x['back'] for x in tt]),'s before stop',q([x['before'] for x in tt]),'gap at the turn',q([x['gap'] for x in tt]),'far',q([x['far'] for x in tt]))
