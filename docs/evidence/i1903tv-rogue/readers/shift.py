"""shift.py: what-if on our keys: the Rogue's damage from its first burst press (Goremaw's Bite or Shadow Dance) for 8 s, and in the 10 s from the boss's first blow / 20 s from the stand; the log beside it."""
from ourrogue import *
import statistics as st
def w(S,t0,L):
    R=rows(S,t0);f=min((r[0] for r in R if r[0]>=0 and r[1] in("Goremaw's Bite",'Shadow Dance')),default=None)
    D=lambda a,b:sum(d[5] for d in S['dmg'] if d[1]==S['g'] and a<=d[0]-t0<b)/1e6
    return f,(D(f,f+8) if f is not None else 0),D(0,L)
for n,L in(('The Hoardmonger',10),('Ridge',20),('Sentinel of Winter',10)):
    for run in RUNS:
        S=load(run)
        for t0,m in anchors(S):
            if m==n: a=w(S,t0,L);print(n,'log',run,'first press',a[0] and round(a[0],1),'its 8 s %.1f'%a[1],f'first {L} s %.1f'%a[2])
    for x in('tk','tf','sx'):
        for S in oload(x+'.sqlite'):
            for t0,m in oanchors(S):
                if m==n: a=w(S,t0,L);print(n,x,S['run'],'first press',a[0] and round(a[0],1),'its 8 s %.1f'%a[1],f'first {L} s %.1f'%a[2])
