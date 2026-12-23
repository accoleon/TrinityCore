from w import *
R=json.load(open('ref.json'))
for sp in('Blood','Arms','Subtlety'):
    print('ref',sp,[(q,round(min([x[7] for x in R['taken'] if x[1]==sp and x[7] and q<=x[0]<q+10] or [0])/1e6,2)) for q in range(100,235,10)])
for s,p,a,b in(('qf','ba',140,225),('qf','bc',170,275),('qf','bd',295,395),('no','ba',195,265),('no','bb',235,305),('qf','bb',325,460)):
    P=next(mj.load(s+'/p',[p]))
    kills=sum(1 for e in P['ev'] if e[2]=='damage' and e[3]=='done' and e[4].get('killed') and e[4].get('target_entry')==245567 and a<=e[0]<=b)
    casts=sum(1 for e in P['ev'] if e[3]=='enemy_cast' and e[4].get('spell')==1238801 and a<=e[0]<=b)
    for sp in('Blood','Arms'):
        g0={v:k for k,v in P['mem'].items()}[sp];print(s,p,sp,'effigy kills',kills,'1238801',casts,[(q,round(min([e[4]['max_hp'] for e in P['ev'] if e[1]==g0 and e[3]=='taken' and e[4].get('max_hp') and q<=e[0]<q+10] or [0])/1e6,2)) for q in range(a,b,10)])
