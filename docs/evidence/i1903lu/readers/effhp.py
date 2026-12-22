import sys,statistics as S; from norm import *; from feasts import hoard
EF=245567
q=lambda v,p:sorted(v)[int(p*(len(v)-1))] if v else float('nan')
for a in sys.argv[1:]:
    tag,lvl=a.split(':'); hp=[];life=[];share=C.defaultdict(list);act=[];others=[]
    for r in (logs() if tag=='logs' else ours(tag)):
        if tag!='logs' and r['level']!=int(lvl): continue
        H=hoard(r)
        for k,v in r['don'].items():
            if k[0]!=EF or not k[1] or v[0][0]>H or k not in r['killed']: continue
            t0=v[0][0]; t1=r['killed'][k]; tot=sum(x[3] for x in v); hp.append(tot); life.append(t1-t0)
            own=lambda x:x[5] if tag=='logs' and x[5] else x[1]
            by=C.Counter()
            for x in v: by[own(x)]+=x[3]
            for p,ro in r['role'].items(): share[r['cls'].get(p),].append(by[p]/max(1,tot))
            # share of all the party's damage in that window that went to the effigy
            al=sum(x[3] for kk,vv in r['don'].items() for x in vv if t0<=x[0]<=t1); act.append(tot/max(1,al)); others.append(al/max(1,t1-t0))
    print(a,len(hp),'damage to kill M',[round(q(hp,p)/1e6,1) for p in(.1,.5,.9)],'first hit to death s',[round(q(life,p),1) for p in(.25,.5,.75)],'share of party damage in its life on it',[round(q(act,p),2) for p in(.25,.5,.75)],'party dps M',[round(q(others,p)/1e6,2) for p in(.25,.5,.75)],'class share',{k[0]:round(S.mean(v),2) for k,v in sorted(share.items())})
