"""reach.py FILE.sqlite... [-v]: members (no tank, no healer) under a Razor Dive in the first two gathers, both sides: seconds beyond 40 yd of the healer, longest such stay, farthest yard; ours with the gate errands that
stood or were begun under a Dive, the member's health then, and the move owner of the stay."""
from unstruck import *
v='-v' in sys.argv;FS=[a for a in sys.argv[1:] if a!='-v'];HR=40
def yd(a,b): return ((a[1]-b[1])**2+(a[2]-b[2])**2)**.5
def at(P,t):
    import bisect
    i=bisect.bisect_left(P,(t,));c=[p for p in P[max(0,i-1):i+1] if abs(p[0]-t)<=2.5]
    return min(c,key=lambda p:abs(p[0]-t)) if c else None
def row(n,L):
    N=len(L);D=0;S=[];st=[];mx=[];err=[];und=[];sec=0;ls=[]
    for K in L:
        hi=end2(K);he=next(g for g in K['members'] if K['members'][g][2]=='healer')
        P={g:sorted(K['pos'].get(g,())) for g in K['members']}
        T=[d for d in trains(K) if 0<=d['a']<=hi and len(d['t'])>2 and K['members'][d['g']][2] not in('tank','healer')]
        for d in T:
            D+=1;cur=0;best=0;m=0;t=d['a']
            while t<=d['b']:
                a,b=at(P[d['g']],t),at(P[he],t);sec+=.5
                if a and b:
                    y=yd(a,b);m=max(m,y)
                    if y>HR: cur+=.5;best=max(best,cur)
                    else: cur=0
                t+=.5
            S.append(best);mx.append(m)
            if best>2: ls.append(f"{K['label']} {d['a']:.0f}-{d['b']:.0f} s {SP.get(K['members'][d['g']][1],K['members'][d['g']][1])} far {best:.1f} s, up to {m:.0f} yd, lowest {d['low']:.0%}")
        for t,g,f,ty,d in K.get('ev',()):
            if f=='gate' and ty=='errand' and 0<=t<=hi and g in K['members']:
                p=at(P[g],t);h=p[3]/p[4] if p and p[4] else None;w=any(x['g']==g and x['a']-.3<=t<=x['b'] for x in trains(K));err.append(h or 0)
                if w: und.append((K['label'],round(t),SP.get(K['members'][g][1]),round(h or 0,2),d.get('yd') and round(float(d['yd']))))
    print(f"{n}: {N} plays, Dives at dealers {D/N:.1f} a play, farther than {HR} yd from the healer for more than 2 s: {sum(s>2 for s in S)} ({sum(s>2 for s in S)/max(1,D):.1%}), seconds of it {sum(S):.0f} of {sec:.0f} ({sum(S)/max(sec,1):.1%}); farthest yard median {q(mx):.0f} p90 {q(mx,.9):.0f} max {max(mx):.0f}"+(f" | errands {len(err)/N:.1f} a play, health at the order p10 {q(err,.1):.0%} median {q(err):.0%}; under a Dive {len(und)}: {und}" if err else ''))
    if v: print('   '+'\n   '.join(ls))
L=[K for K in map(log,[r for r in RUNS if r not in('22759760','27702609')]) if K['level']>=18]
if __name__=="__main__": row("logs +18 and above",L)
if __name__=="__main__":
  for f in FS: row(pathlib.Path(f).stem,[K for K in keys(f) if not(pathlib.Path(f).stem=='wm' and K['label'].split()[1][0] in 'rv')])
