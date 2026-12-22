"""Hits of every Swipe, Primal Wrath and Ravage 0-40 s after the stand against the creatures the party strikes: casts that struck two or fewer."""
import pickle,sys,collections as C
from tl import N; from gcd import SETS
if len(sys.argv)>2: SETS={sys.argv[1]:eval(sys.argv[2])}
DM={'Swipe':106785,'PW':285381,'Rav':441591}
T=C.defaultdict(C.Counter); L=[]
for f,s in SETS.items():
    for k in pickle.load(open(f+'.pkl','rb')).values():
        if k['name'] not in s: continue
        g=[g for g,x in k['members'].items() if x=='Feral'][0]; t0=s[k['name']]
        D=[(r[0]-t0,r[1],r[5]) for r in k['rows'] if r[2]=='damage.done' and r[5]['target_entry']]
        for q,gg,ty,x,y,d in k['rows']:
            if gg!=g or ty not in('rotation.cast_verified','rotation.cast_unverified'): continue
            n=N.get(d['spell']); t=q-d.get('read_ms',300)/1000-t0
            if n not in DM or not 0<=t<40: continue
            h=len({e['target_guid'] for tt,m,e in D if m==g and e['spell']==DM[n] and e['kind']!='periodic' and -.05<=tt-t<.75}); al=len({e['target_guid'] for tt,m,e in D if abs(tt-t)<=2})
            T[n]['0' if h==0 else '1-2' if h<3 else '3+']+=1
            if h<3 and al>=4: L.append((f,k['name'],round(t,1),n,h,al))
print({a:dict(b) for a,b in T.items()}); print(len(L),L)
