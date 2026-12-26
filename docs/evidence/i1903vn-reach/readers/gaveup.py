"""gaveup.py ARCHIVE: every time a healer walks on through a patrol's reach (`way.round` gave_up, a patrol): the member it went for as the lowest beyond 40 yd, its health, whether a creature with the patrol's spawn joined within 10 s, and the deaths in the 60 s after."""
from reach import *
tot=j=0
for k,(l,run,inst,s,e) in KEYS.items():
    if not guids(k,65): continue
    h=guids(k,65)[0]; S={g:series(k,g) for g in guids(k)}; T={g:[r[0] for r in S[g]] for g in S}
    for t,g,p in rows(k,'way','round',guid=h):
        if p.get('result')!='gave_up' or not p.get('patrol'): continue
        a=at(S[h],T[h],t); far=[]
        for m in S:
            x=at(S[m],T[m],t)
            if m!=h and x and a and x[6]&1 and math.dist(x[1:4],a[1:4])>40: far.append((round(100*x[4]/max(1,x[5])),SPEC.get(MEMBERS[m][2]),round(math.dist(x[1:4],a[1:4]))))
        jo=[round(sec(k,u),1) for u,_,q in rows(k,'pull','engaged',t,t+10000) if q.get('spawn_id')==p.get('spawn_id')]
        d=[round(sec(k,u)) for u,_,_ in rows(k,'death','died',t,t+90000)]; tot+=1; j+=bool(jo)
        print(l,round(sec(k,t),1),'patrol',p['spawn_id'],'far',sorted(far),'joined',jo,'deaths in 90 s',d)
print('passes',tot,'joined',j)
