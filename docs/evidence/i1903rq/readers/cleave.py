# creatures struck per Cleave (845) / Whirlwind-like cast in waves of 8+, by Arms' distance to the tank, logs beside ours; other area blows of the same second for the pack in reach
import sys,bisect,math,statistics as st,collections as C; sys.path.insert(0,'.'); import lib
S=lib.load('rg.pkl')
def at(p,t):
    j=min(len(p)-1,bisect.bisect_left(p,(t,))); return p[j][1:3]
for g,ks in (('log',['26968381','22980036']),('+20',[k for k in S if k[:3]=='rga']),('+24',[k for k in S if k[:3]=='rgb'])):
    B=C.defaultdict(list); allr=[]; sp8=[]
    for k in ks:
        x=S[k]; pa,pb=sorted(x.s['pos']['Arms']),sorted(x.s['pos']['Blood'])
        by=C.defaultdict(set)
        for d in x.s['d']:
            if d[1]=='Arms' and d[2]==845: by[round(d[0],0)].add(d[5])
        for t,h in by.items():
            i=int(t)
            if i in range(x.n) and x.trash and len(x.alive[i])>=8 and not x.inboss[i]:
                # the pack struck by anybody within 2 s: creatures that are at the stand
                at_=set().union(*[x.hit[s][q] for s in ('Subtlety','Blood','Elemental','Arms') for q in range(i-2,i+3)])
                r=len(h)/max(1,len(at_|h)); allr.append(r); d=math.dist(at(pa,t),at(pb,t)); B[min(12,int(d)//3*3)].append(r)
    print(g,'casts',len(allr),'share',round(st.mean(allr),2),{f'{a}-{a+3}yd':(len(v),round(st.mean(v),2)) for a,v in sorted(B.items())})
print('casts over 12 yd from the tank: tank walking (over 4 yd/s in 3 s) / standing')
for g,ks in (('log',['26968381','22980036']),('+20',[k for k in S if k[:3]=='rga']),('+24',[k for k in S if k[:3]=='rgb'])):
    c=C.Counter()
    for k in ks:
        x=S[k]; pa,pb=sorted(x.s['pos']['Arms']),sorted(x.s['pos']['Blood'])
        for t in {round(d[0]) for d in x.s['d'] if d[1]=='Arms' and d[2]==845}:
            if t<x.n and len(x.alive[t])>=8 and not x.inboss[t]:
                far=math.dist(at(pa,t),at(pb,t))>12; walk=math.dist(at(pb,t-1.5),at(pb,t+1.5))>12; c[('far' if far else 'near')+(' walking' if walk else ' standing')]+=1
    print(g,dict(c))
