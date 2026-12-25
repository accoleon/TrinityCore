import sys,json,math,collections
from common import *
db=sys.argv[1]; c=open_db(db); run=c.execute('select max(run_id) from keystone_run').fetchone()[0]; Tm=collections.Counter()
for n,i,s,rt,M in keys(c,run):
    S=samples(c,run,M,s,s+261000); h=[g for g in M if 'heal' in M[g][2]][0]; tk=[g for g in M if M[g][2]=='tank'][0]
    ev=c.execute("select t,guid,feature,type,payload from event_row where run_id=? and guid=? and t between ? and ? order by t,id",(run,h,s-5000,s+260000)).fetchall()
    ev=[(t,f,ty,json.loads(p)) for t,g,f,ty,p in ev]
    def state(ms):
        st=[];on=False;err=None;pc=None
        for t,f,ty,p in ev:
            if t>ms: break
            w=p.get('what')
            if w=='way_heal_stand': on=True
            elif w=='way_heal_stand_end': on=False
            if ty=='order' and p.get('kind') in('gate','boon','prep','forage','boss_use'): err=p['kind'] if p['state'] in('issued','accepted','fired') else None
            if ty=='order' and p.get('kind')=='pull_chain' and p['state'] in ('issued','accepted'): pc=p.get('step')
        return ('STAND' if on else '')+(' err:'+err if err else '')+' '+str(pc)
    ep=None
    for q in range(5,260):
        H,T=at(S[h],s+q*1000),at(S[tk],s+q*1000)
        if not(H and T and H[4] and T[4]): 
            far=False
        else: far=math.dist(H[1:3],T[1:3])>40
        if far:
            if ep is None: ep=[q,q,0,0,collections.Counter(),[]]
            H0=at(S[h],s+q*1000-1000)
            ep[1]=q; ep[2]=max(ep[2],math.dist(H[1:3],T[1:3])); mv=math.dist(H[1:3],H0[1:3])>2 if H0 else 0; ep[4][state(s+q*1000)+(' mv' if mv else ' still')]+=1
            ep[5].append(round(H[3]))
        elif ep: 
            H1,T1=[at(S[g],s+(ep[0]-6)*1000) for g in(h,tk)]
            print(rt[4:],n,i,f"{ep[0]}-{ep[1]} max {ep[2]:.0f}",dict(ep[4]),'hp',ep[5][::3]); Tm.update(ep[4]); ep=None
print(Tm.most_common(30))
