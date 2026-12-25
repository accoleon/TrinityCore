"""The 20 s before the second gather stands, member by member beside the own log: casts, seconds standing in a cast or without one, seconds moving, distance to the tank as the pack stands,
large cooldowns spent there. The log's 20 s end at the start of its best 15 s. python3 draw.py <archive> <run>"""
from base import *
BIG={'Shadow Dance','Secret Technique','Goremaw\'s Bite','Takedown','Boomstick','Call Dreadstalkers','Colossus Smash','Bladestorm','Avatar','Arcane Surge','Touch of the Magi','Summon Demonic Tyrant','Halo','Sundering'}
SP={v:k for k,v in SPEC.items()}|{'Priest-Shadow':258}
c=open_db(sys.argv[1]); run=int(sys.argv[2]); A=C.defaultdict(list); LG={}
for r in ROUTES:
    a=logbest(r)[1]
    for p,(sp,ro) in refs[r]['pl'].items():
        if ro!='dps': continue
        nm=lambda x: casts[r]['ab'].get(x[2],str(x[2]))
        k={(round(x[0],1),nm(x)) for x in casts[r]['casts'] if x[1]==p and x[3]=='cast' and x[2]!=1 and a-20<=x[0]<a}
        LG[r,SP[sp]]=(len(k),len({int((t-a)//5) for t,_ in k}),[q for _,q in sorted(k) if q in BIG])
for n,i,s,rt,M in keys(c,run):
    r=rt[4:]
    if r not in ROUTES: continue
    G=gathered(c,run,M)
    if len(G)<2: continue
    t=G[1]; S=samples(c,run,M,t-21000,t+1000); tank=[g for g in M if M[g][2]=='tank'][0]
    for g,(nn,sp,ro) in M.items():
        if ro!='dps': continue
        q=c.execute("select t,x/100.0,y/100.0,flags,spell from member_sample where run_id=? and guid=? and t between ? and ? order by t",(run,g,t-20000,t)).fetchall(); mv=ca=idle=0
        for a,b in zip(q,q[1:]):
            dt=(b[0]-a[0])/1000
            if math.hypot(a[1]-b[1],a[2]-b[2])/max(dt,.01)>2: mv+=dt
            elif a[4]: ca+=dt
            else: idle+=dt
        cs=c.execute("select t,json_extract(payload,'$.spell') from event_row where run_id=? and guid=? and type in('cast_verified','cast_unverified') and t between ? and ?",(run,g,t-20000,t)).fetchall()
        X,T=at(S[g],t),at(S[tank],t); yd=math.hypot(X[1]-T[1],X[2]-T[2]) if X and T else -1
        A[r,sp].append((n,len(cs),ca,idle,mv,yd,[spell(q) for _,q in cs if spell(q) in BIG]))
late=[];near=[]
for (r,sp),v in sorted(A.items()):
    l=LG.get((r,sp)); print(r,SPEC.get(sp,sp),'LOG casts %d, 5 s bins with one %d of 4, %s'%(l[0],l[1],'/'.join(l[2]) or '-') if l else '')
    for x in v:
        print('     %s casts %2d standing in a cast %4.1f s, idle %4.1f, moving %4.1f, %2.0f yd at the stand | %s'%(*x[:6],'/'.join(x[6]) or '-')); (late if x[5]>25 else near).append(x)
f=lambda v:'n %d casts %.1f in a cast %.1f s idle %.1f moving %.1f'%(len(v),*(sum(x[k] for x in v)/max(1,len(v)) for k in(1,2,3,4)))
print('over 25 yd as the pack stands:',f(late)); print('within 25 yd:',f(near)); print('log: casts %.1f'%(sum(l[0] for l in LG.values())/len(LG)))
