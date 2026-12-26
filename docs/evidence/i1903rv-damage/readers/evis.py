from mix import *; import statistics as S
r=[]
for route in ('blood','log-24953478','log-23320902','log-24460440'): r+=[(e[0],e[2],e[4],e[6],e[3],route) for e in refev(route) if e[4] in(196819,1269205)]
def pair(rows,lab):
    A=C.defaultdict(list)
    base=[x for x in rows if x[2]==196819 and x[1]]
    for x in rows:
        if x[2]!=1269205 or not x[1]: continue
        c=[b for b in base if b[4]==x[4] and b[5]==x[5] and -0.2<=x[0]-b[0]<=2.5]
        if c:
            q=min(c,key=lambda b:abs(x[0]-b[0])); A[(int(x[3]),int(q[3]))].append(x[1]/q[1])
    print(lab,{k:(len(v),round(S.median(v),2),round(min(v),2),round(max(v),2)) for k,v in A.items()},'n',sum(x[2]==1269205 for x in rows))
pair(r,'log (crit of echo, crit of eviscerate): n, median ratio, min, max')
o=[]
for i,P in enumerate(ours(J+'rh.sqlite','blood')):
    u=dict(P.d.execute('select id,entry from unit'))
    o+=[((t-P.st)/1000,a,sp,bool(fl&2),tg,i) for t,sp,a,fl,tg in P.d.execute('select t,spell,amount,flags,target from damage_done where run_id=? and instance_id=? and spell in (196819,1269205)',(P.run,P.inst))]
pair(o,'ours')
for lab,rows in (('log',[x for x in r if x[5]=='blood']),('ours',o)):
    e=[x[1] for x in rows if x[2]==1269205 and not x[3] and x[1]]; b=[x[1] for x in rows if x[2]==196819 and not x[3] and x[1]]
    lone=[x for x in rows if x[2]==1269205 and not any(y[2]==196819 and y[4]==x[4] and y[5]==x[5] and -0.2<=x[0]-y[0]<=2.5 for y in rows)]
    print(lab,'non-crit echo quartiles',[round(q) for q in S.quantiles(e,n=4)],'eviscerate',[round(q) for q in S.quantiles(b,n=4)],'zero',sum(1 for x in rows if x[2]==196819 and not x[1]),sum(1 for x in rows if x[2]==1269205 and not x[1]),'echoes',len([x for x in rows if x[2]==1269205]),'without an eviscerate',len(lone),'their non-crit median',S.median([x[1] for x in lone if not x[3]] or [0]))
