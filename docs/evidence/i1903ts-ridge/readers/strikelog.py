"""strikelog.py: the logs: every Pulverize 1240280 begun in the 8 s before a wind of the ridge: where the tank and the members stood as it began, how far the tank
and the farthest member moved up to the wind and 6 s into it, and the yards between the tank and the farthest member as the wind began."""
import base,json,math
from sec import at
W={}
for l in open('../../i1903tk/tree/docs/evidence/i1903tk-ridge/tables/log-wind.txt'):
    if l[:1].isdigit() and 'winds [(' in l: W[l.split()[0]]=eval(l.split('winds ')[1].split(' Avatar')[0])
n=0
for run,ws in W.items():
    S=base.log(run);o=S['from'];M=S['members'];tk=S['tank']
    for a,*_ in ws:
        for t in sorted({round(e[0],1) for e in S['enemy'] if e[1]=='begin' and e[2]==1240280 and o+a-8<=e[0]<=o+a}):
            p=at(S,tk,t);q=at(S,tk,o+a);r=at(S,tk,o+a+6)
            if not(p and q and r): continue
            f=[math.dist(x,q) for g in M if g!=tk and (x:=at(S,g,o+a))]
            n+=1;print(run,'wind',a,'strike begins',round(t-o-a,1),'tank moved',round(math.dist(p,q)),'then',round(math.dist(q,r)),'members yd',sorted(round(x) for x in f))
print('strikes',n)
