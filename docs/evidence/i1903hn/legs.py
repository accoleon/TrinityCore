import pickle,math,sys,statistics as S
out=[]
for f in sys.argv[1:]:
  P=pickle.load(open(f,'rb'))
  for s,p in sorted(P.items()):
    M=p['members'];tank=[g for g,v in M.items() if v=='Brew'][0];R=[r for r in p['rows'] if -2<=r[0]<=90]
    ch=[(t,d) for t,g,k,x,y,d in R if k=='pull.chain' and g==tank]
    f1=lambda r,a=0:next((t for t,d in ch if d['result']==r and t>=a),None)
    hop=next((t for t,g,k,x,y,d in R if k=='navlink.cross' and d['result']=='hop' and g==tank),None)
    cr=next((t for t,g,k,x,y,d in R if k=='navlink.cross' and d['result']=='crossed' and g==tank),None)
    b=f1('begin');rg=f1('regroup',b or 0);st=f1('stand',b or 0)
    tg=next((d.get('tags') for t,d in ch if d['result']=='stand_plan'),None)
    n=next((d.get('spawns') for t,d in ch if d['result']=='begin'),None)
    tgts=[t for t,d in ch if d['result']=='target' and t>=(b or 0) and t<(rg or 1e9)]
    pos=[];
    for t,g,k,x,y,d in R:
        if g==tank and x and (not pos or t-pos[-1][0]>=.4): pos.append((t,x,y))
    def walk(a,c):
        q=[z for z in pos if a-.3<=z[0]<=c+.3]; w=sum(math.dist(q[i][1:],q[i+1][1:]) for i in range(len(q)-1))
        slow=sum(q[i+1][0]-q[i][0] for i in range(len(q)-1) if math.dist(q[i][1:],q[i+1][1:])/(q[i+1][0]-q[i][0])<4)
        return w,slow
    end=st or (rg and rg+15) or 60
    haz=0;h0=None
    for t,g,k,x,y,d in R:
        if g!=tank or not b or not b<=t<=end: continue
        if k=='owner.claim' and d['owner']=='hazard' and h0 is None: h0=t
        if (k=='avoid.hazard' and d['what']=='clear' or k=='owner.release' and d['owner']=='hazard') and h0: haz+=t-h0;h0=None
    mv=[(round(t-(rg or 0),1),d.get('name') or d['spell'],M[g]) for t,g,k,x,y,d in R if (k=='encounter.move_ability' and g==tank or k=='encounter.gather_speed') and d['result']=='ok' and b and b<=t<=end]
    print(f"== {s} n={n} tags={tg} hop {hop and round(hop,1)} crossed {cr and round(cr,1)} begin {b and round(b,1)} regroup {rg and round(rg,1)} stand {st and round(st,1)}")
    if not b: continue
    e=[b]+tgts[1:]+[rg or end,end]
    print('   legs:',' | '.join(f"{e[i+1]-e[i]:.1f}s {walk(e[i],e[i+1])[0]:.0f}yd slow{walk(e[i],e[i+1])[1]:.1f}" for i in range(len(e)-1)),f"| hazard held {haz:.1f}s")
    print('   moves (from turn back):',mv)
