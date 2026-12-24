from common import *
# Harsh Winds hits: were the members entombed when the wind struck, and since when; what order they had
for n,rn in (SETS if len(sys.argv)<2 else [(LIVE,int(a)) for a in sys.argv[1:]]):
    c=Counter(); ex=[]
    for k in keys(n,rn):
        if not k.snow: continue
        h=k.q("select t,guid from damage_taken where run_id=? and instance_id=? and spell=1252825 and t between ? and ? order by guid,t",rn,k.inst,k.snow,k.hi)
        ep=[]
        for t,g in h:
            if g not in k.members: continue
            if ep and ep[-1][0]==g and t-ep[-1][2]<4000: ep[-1][2]=t; ep[-1][3]+=1
            else: ep.append([g,t,t,1])
        for g,a,b,m in ep:
            tt=k.q("select t from damage_taken where run_id=? and instance_id=? and guid=? and spell=1241464 and t between ? and ? order by t",rn,k.inst,g,a-12000,b+2100)
            held=[x for x, in tt if x>=a-2100]
            dead=k.q("select count(*) from damage_taken where run_id=? and instance_id=? and guid=? and killed=1 and t between ? and ?",rn,k.inst,g,a,b+3000)[0][0]
            key=('entombed' if held else 'free')
            c[key,'episodes']+=1; c[key,'hits']+=m; c[key,'dead']+=dead>0
            if held: ex.append((k.suf,round(k.s(a)),k.members[g][0][:4],'tomb ticks before',len([x for x,in tt if x<a]),'wind hits',m,'dead' if dead else ''))
    print(n,dict(c)); print('  ',ex[:25])
