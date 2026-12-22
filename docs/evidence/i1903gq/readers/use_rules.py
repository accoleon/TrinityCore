"""gate.py: heavy windows (7+ creatures, survive.py's rule) in the 20 s of barriers after each use of the vessel, party run 1:
as recorded; B, a use while the tank still gathers (pull/stand_pack s < 0) waits for the stand; C, it waits until 70 percent of the pack is stacked there.
A later use keeps its recorded time unless the cooldown (120 s, less 30 s for each death between) is not over; then it waits for it."""
from a5 import *
def rule(r,mode):
    ev=r.d['ev']; S=[(e[0],e[5]['s'],e[5]['near']/max(1,e[5]['fighting'])) for e in ev if e[2]=='pull/stand_pack']; ts=[s[0] for s in S]
    K=[e[0] for e in ev if e[2]=='damage/taken' and e[1] in r.role and e[5].get('killed')]
    u=[e[0] for e in ev if e[2]=='trinket/used' and e[5]['spell']==1291894 and e[5]['result']==0 and e[0]<r.hoard]; v=[]; mv=[]
    for x in u:
        z=x
        if v: z=max(z,v[-1]+max(0,120-30*sum(v[-1]<k<x for k in K)) if v[-1]!=u[len(v)-1] else z)
        if mode:
            i=bisect.bisect(ts,z)-1
            while 0<=i<len(S) and abs(S[i][0]-z)<1.5 and (S[i][1]<0 or mode=='C' and S[i][2]<.7):
                i+=1
                if i<len(S): 
                    if S[i][0]-z>3: break
                    z=S[i][0]
        v.append(z)
        if z>x+.6: mv.append((r.n,round(x),round(z)))
    return v,mv
if __name__=='__main__':
    for lab,P in (('ours +24',P24),('ours +20',P20)):
        R=[(ours(n),[x['t'] for x in our_rows(n)]) for n in P]; T=sum(len(w) for _,w in R)
        for mode in (None,'B','C'):
            A=0; M=[]; full=0
            for r,w in R:
                v,mv=rule(r,mode); M+=mv; A+=sum(any(a+1.6<=t+1.5<=a+22 for a in v) for t in w)
            print(lab,mode or 'recorded','windows',T,'in the 20 s of barriers',A,f'({A/T:.0%})','moved',len(M),M)
