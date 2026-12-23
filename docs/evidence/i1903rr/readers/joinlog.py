"""joinlog.py: creatures joining a trash fight that is on (6+ alive, over 1M/s in the 6 s before): the tank's place 6 s before, at the join and 10 s after, party damage 10 s before and 15 s after"""
import lib,math,bisect,sys
S=lib.load('S.pkl'); Q=('Blood','Arms','Subtlety','Elemental','Holy')
for k in ['26968381','22980036']+['rg'+x for x in('aa','ab','ac','ad','ba','bb','bc','bd')]:
    s=S[k]; T=s.s['pos']['Blood']; tt=[x[0] for x in T]; at=lambda t:T[max(0,bisect.bisect(tt,t)-1)][1:]
    dm=lambda a,b:sum(s.dmg[m].get(i,0) for m in Q for i in range(int(a),int(b)))/max(1,int(b)-int(a))/1e6
    first={}
    for t in range(s.n):
        for g in s.alive.get(t,()): first.setdefault(g,t)
    used=-99
    for t in range(8,s.n-16):
        if s.inboss[t] or t<used+10: continue
        new=[g for g in s.alive.get(t+2,()) if t<=first[g]<=t+2]; old=[g for g in s.alive.get(t-1,())]
        if len(new)<2 or len(old)<6 or dm(t-6,t)<1.0: continue
        used=t; b,a=at(t-6),at(t+10); out=max(math.dist(b,at(i)) for i in range(t-6,t+11))
        print('%s %4d s: %2d alive + %d | tank farthest %3.0f yd, %3.0f yd away 10 s after | M/s before %.1f, 0-15 s after %.1f'%(k,t,len(old),len(new),out,math.dist(a,b),dm(t-10,t),dm(t,t+15)))
