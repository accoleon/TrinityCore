"""What closes an Earthwhisper Tender's distance: each excursion (beyond 8 yd for 3 s or more, then within it for 3 s) from its
farthest second to its arrival: yards the Tender walked, yards the tank came, and what happened to the Tender in it."""
import sys; sys.path.insert(0,'/tmp/gu')
from lib import *
F=[r for r in pickle.load(open('/tmp/gu/refs.pkl','rb')) if r['e']==241814 and r['lv']>20]
O=[r for r in pickle.load(open('/tmp/gu/dist.pkl','rb')) if r['e']==241814]
def exc(ser):
    k=[(i,a) for i,a in enumerate(ser) if a]; i=0; out=[]
    while i<len(k):
        if k[i][1][0]>8:
            j=i
            while j<len(k) and not all(z[1][0]<=8 for z in k[j:j+3]): j+=1
            if j-i>=3: out.append((k[i][0],max(range(i,min(j,len(k))),key=lambda q:k[q][1][0]),j,k))
            i=j
        else: i+=1
    return out
ev={}
for n in PARTIES:
    o=load(n); 
    for g in o.entry:
        if o.entry[g]!=241814: continue
        low=int(g.rsplit('-',1)[1],16)
        ints=[(t,q['kick_spell']) for t,_,q in o.kick if q['victim_guid']==low and q['result']=='interrupted']
        casts=[(t,'begincast' if b else 'cast',p['spell']) for t,b,p in o.casts[(241814,low)]]
        ev[(n,g)]=(casts,ints,[(t,g2) for t,g2 in o.deaths])
def go(rows,ours):
    A=[]
    for r in rows:
        if ours: c,i,_=ev[(r['p'],r['g'])]; deb=[]
        else: c,i=r['casts'],[(a[0],a[2]) for a in r['ints']]; deb=[(t,n) for t,y,n in r['deb'] if y=='applydebuff' and n and any(w in n for w in('Grip','Sweep','Storm Bolt','Incapac','Sap','Gouge','Kidney','Cheap','Shockwave','Typhoon','Vortex','Bash','Asphyx','Roar','Thunderst','Fury','Provoke'))]
        f=r['first']
        for s0,pk,j,k in exc(r['ser']):
            end=j<len(k); a=k[pk]; b=k[j] if end else k[-1]
            # projection on the line between them at the farthest second
            d=a[1][0]; ux,uy=(a[1][3]-a[1][1])/d,(a[1][4]-a[1][2])/d
            m=(b[1][1]-a[1][1])*ux+(b[1][2]-a[1][2])*uy; tk=-((b[1][3]-a[1][3])*ux+(b[1][4]-a[1][4])*uy)
            t0,t1=f+a[0],f+b[0]
            A.append(dict(r=r,start=s0,peak=d,secs=b[0]-s0,close=b[0]-a[0],end=end,mob=m,tank=tk,ints=[x for x in i if f+s0-1<=x[0]<=t1],fin=[x for x in c if x[1]=='cast' and f+s0<=x[0]<=t1],beg=[x for x in c if x[1]=='begincast' and f+s0<=x[0]<=t1],deb=[x for x in deb if f+s0-1<=x[0]<=t1]))
    return A
if __name__=='__main__':
    for tag,A in(('refs +21..+25',go(F,0)),('ours +20 before a first death',go([r for r in O if level(r['p'])==20 and r['before']],1)),('ours +24 before',go([r for r in O if level(r['p'])==24 and r['before']],1)),('ours after a first death',go([r for r in O if not r['before']],1))):
        E=[a for a in A if a['end']]; print('==',tag,'excursions',len(A),'ending in the stack',len(E),'ending with its death or the record',len(A)-len(E))
        cause=C.Counter()
        for a in E:
            w='the tank came back (over half of the closing)' if a['tank']>a['mob'] else 'the Tender walked'; k='interrupted in it' if a['ints'] else 'stopped' if a['deb'] else 'neither'
            cause[(w,k)]+=1
        for k,v in cause.most_common(): print('   ',v,k)
        print('    farthest yd',med([a['peak'] for a in E]),'seconds',med([a['secs'] for a in E]),'mean',round(st.mean([a['secs'] for a in E]),1),'farthest to arrival s',med([a['close'] for a in E]),'Tender walked',med([a['mob'] for a in E]),'tank came',med([a['tank'] for a in E]),'| interrupts',sum(len(a['ints']) for a in E),'casts begun',sum(len(a['beg']) for a in E),'finished',sum(len(a['fin']) for a in E),'| stops',dict(C.Counter(n for a in E for _,n in a['deb'])))
        s=sum(a['secs'] for a in A); print('    per 10 s outside: interrupts %.2f casts begun %.2f finished %.2f'%tuple(10*sum(len(a[q]) for a in A)/s for q in('ints','beg','fin')))
    for a in go(F,0): print('ref',a['r']['p'],a['r']['g'][1],'at %.0f+%d peak %.0f secs %d mob %.0f tank %.0f int %s begun %d fin %d %s %s'%(a['r']['first'],a['start'],a['peak'],a['secs'],a['mob'],a['tank'],[round(x[0]-a['r']['first']) for x in a['ints']],len(a['beg']),len(a['fin']),[(round(t-a['r']['first']),n) for t,n in a['deb']],'' if a['end'] else 'NOT IN'))
    for a in go(O,1): print('our',a['r']['p'],a['r']['g'][-4:],'before' if a['r']['before'] else 'after','at %.0f+%d peak %.0f secs %d mob %.0f tank %.0f int %s begun %d fin %d %s'%(a['r']['first'],a['start'],a['peak'],a['secs'],a['mob'],a['tank'],[round(x[0]-a['r']['first']) for x in a['ints']],len(a['beg']),len(a['fin']),'' if a['end'] else 'NOT IN'))
