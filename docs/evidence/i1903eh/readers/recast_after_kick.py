import json,statistics as s
from collections import defaultdict
W='/home/accoleon/wowmidnight-runtime/evidence/i1903eh/'
R=json.load(open(W+'ref_casts.json'))['rows']; O=json.load(open(W+'ours_casts.json'))
def go(name,rows,key,t,e,how,sp):
    by=defaultdict(list)
    for r in rows: by[key(r)].append(r)
    g=defaultdict(list); late=[]
    for k,v in by.items():
        v.sort(key=t)
        for a,b in zip(v,v[1:]):
            if a['spell'] in sp and a['how']=='interrupted' and t(b)-t(a)<25:
                g['int->next begin'].append(t(b)-e(a)); g['begin->next begin'].append(t(b)-t(a)); 
                late.append(((e(a)-t(a)),t(b)-t(a)))
    print(name,{k:(len(x),round(s.quantiles(x,n=4)[0],2),round(s.median(x),2),round(s.quantiles(x,n=4)[2],2)) for k,x in g.items()})
    for lo,hi in((0,.5),(.5,1),(1,1.5),(1.5,2.5)):
        x=[b for a,b in late if lo<=a<hi]
        if len(x)>5: print('   kicked at',lo,hi,'n',len(x),'median begin->next',round(s.median(x),2))
sp={1241214,1297696}
go('ref all Tender',[r for r in R if r['entry']==241814],lambda r:(r['run'],tuple(r['unit'])),lambda r:r['t'],lambda r:r['end'],None,sp)
go('ours Tender',[r for r in O if r['entry']==241814],lambda r:(r['arch'],r['run'],r['inst'],r['cguid']),lambda r:r['t']/1000,lambda r:r['end']/1000,None,sp)
# begun per minute of 7+ target seconds needs seconds; print simultaneous casters: overlap of open casts
def overlap(rows,key,t,L):
    by=defaultdict(list); 
    for r in rows: by[key(r)].append(t(r))
    n=m=0
    for v in by.values():
        v.sort()
        for i,a in enumerate(v):
            n+=1; m+=any(0<=b-a<L for b in v[i+1:i+4])
    return n,m,round(m/n,2)
print('another kickable cast begins within 1 s: ref+18',overlap([r for r in R if r['spell'] in sp and (r['level'] or 0)>=18],lambda r:r['run'],lambda r:r['t'],1),'ours',overlap([r for r in O if r['spell'] in sp],lambda r:(r['arch'],r['run'],r['inst']),lambda r:r['t']/1000,1))
