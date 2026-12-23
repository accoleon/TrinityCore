from plib import *
name={}
for k,P in PR.items():
    for s,m in P['m'].items(): name[m['g']]=s
rows=G_=[]
mw=C.defaultdict(list)
for t,g,p in db.execute("select t,guid,payload from event where run_id=3 and feature='pull' and type='chain' and (payload like '%member_wait%' or payload like '%member_to_puller%' or payload like '%party_approach%') order by t"): mw[g].append((t,json.loads(p)))
n=0;L=C.defaultdict(list)
for k,P in sorted(PR.items()):
    prev=None
    for r in P['sp']:
        first=r[2] and not(prev and prev[2] and r[0]-prev[0]<3000); prev=r
        if not first or len(r[7])<8: continue
        n+=1;out=[]
        for s in AR:
            m=P['m'][s];p=pos(m,r[0])
            y=d2(*p,r[4],r[5]) if p else -1
            # seconds until within 10 (melee) / 30 yd
            lim=10 if s!='Shaman-Elemental' else 28
            arr=next((q[0] for q in P['sp'] if r[0]<=q[0]<r[0]+30000 and pos(m,q[0]) and d2(*pos(m,q[0]),q[4],q[5])<=lim),None)
            L[s].append(((arr-r[0])/1000 if arr else 30))
            w=[x for x in mw[m['g']] if r[0]-25000<x[0]<=r[0]+3000 and x[1]['result']=='member_wait']
            o=order(m,r[0]);ow=owner(m,r[0])
            out.append(f"{s[:4]} {y:.0f}yd in {(arr-r[0])/1000 if arr else 30:.0f}s [{' '.join(x['at']+'/'+x['why']+'@%.0f'%((t-r[0])/1000)+'(%d/%d)'%(x['member_sec'],x['puller_sec']) for t,x in w[-3:])}] {o[1]['role']+' '+o[1]['target'][:9] if o else '-'} {ow[1] if ow else ''}")
        print(k,int(r[0]),'ch',r[8],'n',len(r[7]),'\n    '+'\n    '.join(out))
for s,v in L.items(): print(s,len(v),'arrives after s: quartiles',[round(x,1) for x in S.quantiles(v,n=4)],'mean %.1f'%S.mean(v),'at once %d'%sum(x<=.5 for x in v))
