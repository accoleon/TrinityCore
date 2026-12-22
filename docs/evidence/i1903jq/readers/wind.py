"""wind.py RUN - trash seconds of the wind's area by the second of the wind's cycle (0: it blows for 10 s, a new one every 50 s): creatures struck by a dealer, share of seconds it strikes nothing, creatures alive, dealers' median distance to
the tank; ours by the shelter's phase rows, the reference by its one hit wind (660 s, 1252825) and the 50 s period, 560 to 860 s"""
import sys; from lib import *
def near(p,k,t):
    v=p['pos'].get(k) or []; i=bisect.bisect_left(v,(t,)); c=[x for x in v[max(0,i-1):i+1] if abs(x[0]-t)<=1.5]
    return min(c,key=lambda x:abs(x[0]-t))[1:3] if c else None
def cycles(p):
    if not p['rows']: return [560,610,660,710,760,810]
    b=[]
    for t,k,K,d in p['rows']:
        if K=='shelter.phase' and d.get('phase')=='warning' and d.get('result')=='seek':
            w=t+d['ms_until_wind']/1000
            if not b or w-b[-1]>15: b.append(w)
            else: b[-1]=w
    return b
def table(name,Ps):
    B=C.defaultdict(lambda:[0,0,0,0,[]]); n=0
    for p in Ps:
        cy=cycles(p); G=grid(p); n+=len(cy); act=set(G['act'])
        for c in cy:
            for s in range(int(c)-10,int(c)+30):
                if s in act:
                    tk=near(p,'Brewmaster',s)
                    for k in MEL:
                        if G['dead'](k,s): continue
                        b=B[(s-int(c))//5*5]; b[0]+=1; b[1]+=len(G['S'][k][s]); b[2]+=not G['S'][k][s]; b[3]+=len(G['A'][s]); m=near(p,k,s)
                        if m and tk: b[4].append(math.dist(m,tk))
    print(f'{name}: {n} cycles; second: dealer seconds / struck / share with nothing struck / alive / yd to the tank'); print('   ',' | '.join(f'{k}: {b[0]} / {b[1]/b[0]:.1f} / {b[2]/b[0]:.2f} / {b[3]/b[0]:.1f} / {st.median(b[4] or [0]):.0f}' for k,b in sorted(B.items())))
if __name__=='__main__':
    table('reference +24',[load('ref')['ref']]); P=load(sys.argv[1])
    for lv in(20,24): table(f'{sys.argv[1]} +{lv}',[p for p in P.values() if p['level']==lv])
