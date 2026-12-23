from plib import *
exec(open('/tmp/pt/replay.py').read().split("print('recorded orders")[0].split("R=C.defaultdict(C.Counter)")[0])
rows=[]
for k,P in PR.items():
    for s in ('Rogue-Subtlety','Warrior-Arms'):
        m=P['m'][s];op={}
        for t,o in m['o']:
            i=o['order_id']
            if o['role']!='guard': continue
            if o['state'] in('issued','accepted','fired'): op.setdefault(i,(t,o));continue
            if i not in op: continue
            t0,o0=op.pop(i);x=far(P,t0,o0['target_entry'])
            if not x or not x[1] or len(x[0][7])<8: continue
            r,_=x;U=r[7];f=lambda a,b:sum(d2(a,b,u[1],u[2])<=8 for u in U);p=pos(m,t0);cs=[u for u in U if u[0]==o0['target_entry']]
            e=pos(P['m']['Shaman-Elemental'],t0)
            q=max(cs,key=lambda u:d2(u[1],u[2],r[4],r[5]))
            rows.append((k,int(t0),s[:3],o0['target'][:9],'dur %.1f'%((t-t0)/1000),'s%.0f'%r[1],r[3],'n%d'%len(U),'cleave %d best %d'%(f(q[1],q[2]),max(f(u[1],u[2]) for u in U)),'tank %.0f'%d2(q[1],q[2],r[4],r[5]),'dealer %.0f'%d2(*p,q[1],q[2]) if p else '','ele %.0f kick %.0f'%(d2(*e,q[1],q[2]),left((k,'Shaman-Elemental'),t0)) if e else '',o['state'],o.get('reason')))
for x in sorted(rows,key=lambda z:-float(z[4][4:]))[:40]: print(*x)
