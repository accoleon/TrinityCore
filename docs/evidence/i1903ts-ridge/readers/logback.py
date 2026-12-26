"""logback.py: the logs as the wind begins near the ridge's stand: yards of each member to the tank then, the seconds until it is within 15 yd of it, and the ticks of the wind it took up to then."""
import base,json,math,statistics as st
from sec import at
L=json.load(open('logs.json'));far=[]
W={}
for l in open('../../i1903tk/tree/docs/evidence/i1903tk-ridge/tables/log-wind.txt'):
    if l[:1].isdigit() and 'winds [(' in l: W[l.split()[0]]=eval(l.split('winds ')[1].split(' Avatar')[0])
import logwind_id
for run,ws in W.items():
    S=base.log(run);o=S['from'];M=S['members'];tk=S['tank']
    for a,b,*_ in ws[:2]:
        for g in M:
            if g==tk: continue
            P=lambda t:(at(S,g,t),at(S,tk,t))
            d=lambda t:(lambda p:math.dist(*p) if all(p) else None)(P(t))
            y=d(o+a);back=next((x/2 for x in range(0,80) if (d(o+a+x/2) or 99)<=15),None)
            tick=sum(1 for r in S['taken'] if r[1]==g and r[4] in logwind_id.WIND and o+a<=r[0]<=o+a+(back or 40))
            far.append((run,a,M[g][1],y and round(y),back,tick))
print('members',len(far),'over 30 yd',sum((f[3] or 0)>30 for f in far))
for f in far:
    if (f[3] or 0)>20: print(*f)
