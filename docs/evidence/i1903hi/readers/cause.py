"""Seconds of a dealer's gaps (over 1.35 s between global cooldowns), 0-40 s after the stand, by cause: an area refused for a creature
nobody pulled, an escape from ground, neither. All five windows sets; every member's refusals counted. cause.py [Spec]"""
import pickle,sys,collections as C,statistics as st
from tl import N; from gcd import SETS,OFFG
spec=sys.argv[1] if len(sys.argv)>1 else 'Feral'
if len(sys.argv)>3: SETS={sys.argv[2]:eval(sys.argv[3])}
for f,s in SETS.items():
    tot=C.Counter();out=[]
    for k in pickle.load(open(f+'.pkl','rb')).values():
        if k['name'] not in s: continue
        g=[g for g,x in k['members'].items() if x==spec][0]; t0=s[k['name']]
        S=sorted((r[0]-r[5].get('read_ms',300)/1000-t0,N.get(r[5]['spell'],str(r[5]['spell']))) for r in k['rows'] if r[1]==g and r[2] in('rotation.cast_verified','rotation.cast_unverified') and r[5].get('why')!='cancelled_by_core')
        S=[x for x in S if x[1] not in OFFG and -2<x[0]<41]
        ref=[(r[0]-t0,r[5]['refused']) for r in k['rows'] if r[1]==g and r[2]=='pull.open_refused' and r[5].get('kind')=='rotation_area']
        hz=[r[0]-t0 for r in k['rows'] if r[1]==g and r[2]=='avoid.hazard' and r[5].get('what')=='ground']
        c=C.Counter()
        for a,b in zip(S,S[1:]):
            e=b[0]-a[0]-1
            if e<=.35 or not 0<=a[0]<40: continue
            n=sum(x[1] for x in ref if a[0]+.8<=x[0]<=b[0]+3.2 and (x[0]<=b[0] or x[1]>5))
            w='refused' if n>=8 or (any(a[0]+.9<=x[0]<=b[0] for x in ref) and e>.8) else 'ground' if any(a[0]+.5<=t<=b[0] for t in hz) else 'other'
            c[w]+=e
        out.append((k['name'],{a:round(b,1) for a,b in c.items()})); tot+=c
    n=len(out); print(f,out,'mean',{a:round(b/n,2) for a,b in tot.items()})
