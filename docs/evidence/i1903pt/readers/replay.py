# The new escort and guard rules over the recorded orders on packs of 8 or more: who would go, what is withheld, and what the
# caster did after the recorded order (its distance to the tank 5 and 10 s after the start).
from plib import *
KCD={'Rogue-Subtlety':15,'Warrior-Arms':15,'Shaman-Elemental':12};RY={'Shaman-Elemental':30}
FOC=1.4
kick=C.defaultdict(list);dm=C.defaultdict(list);hp=C.defaultdict(lambda:C.defaultdict(float));gs={m['g']:(k,s) for k,P in PR.items() for s,m in P['m'].items()}
for t,g,p in db.execute("select t,guid,payload from event where run_id=3 and feature='rotation' and type='interrupt_outcome' order by t"):
    if g in gs: kick[gs[g]].append(t)
for t,g,p in db.execute("select t,guid,payload from event where run_id=3 and feature='damage' and type='done' order by t"):
    if g in gs:
        j=json.loads(p);dm[gs[g]].append((t,j['amount']));hp[j['target_entry']][gs[g][0],j['target_guid']]+=j['amount']
MH={e:sorted(v.values())[int(len(v)*.75)] for e,v in hp.items()}
DT={a:([x[0] for x in v],[0]) for a,v in dm.items()}
for a,v in dm.items():
    for x in v: DT[a][1].append(DT[a][1][-1]+x[1])
def rate(a,t,w=12000):
    T,Sx=DT.get(a,([],[0]));return (Sx[bisect.bisect_right(T,t)]-Sx[bisect.bisect_left(T,t-w)])/(w/1000)
def left(a,t):
    v=kick[a];i=bisect.bisect_right(v,t)-1
    return max(0,KCD[a[1]]-(t-v[i])/1000) if i>=0 else 0
def far(P,t,e):
    r=spat(P,t,1500)
    if not r: return None
    c=[u for u in r[7] if u[0]==e]
    return r,max(c,key=lambda u:d2(u[1],u[2],r[4],r[5])) if c else None
R=C.defaultdict(C.Counter);sec=C.defaultdict(float);after=C.defaultdict(list);cov=C.defaultdict(list)
for k,P in PR.items():
    for s in AR:
        m=P['m'][s];op={}
        for t,o in m['o']:
            i=o['order_id']
            if o['role'] not in('escort','guard'): continue
            if o['state'] in('issued','accepted','fired'): op.setdefault(i,(t,o));continue
            if i not in op: continue
            t0,o0=op.pop(i);x=far(P,t0,o0['target_entry'])
            if not x or not x[1] or len(x[0][7])<8: continue
            r,q=x;n=len(r[7]);U=r[7];f=lambda a,b:sum(d2(a,b,u[1],u[2])<=8 for u in U)
            oth=sum(u[3]/100*MH.get(u[0],0) for u in U if u is not q);h=q[3]/100*MH.get(q[0],0)
            pr=sum(rate((k,z),t0) for z in AR)
            c=[]
            for z in AR:
                p=pos(P['m'][z],t0)
                if not p: continue
                rg=z in RY;w=max(0,d2(*p,q[1],q[2])-4-(RY.get(z,0)-3 if rg else 0));aw=w/7 if rg else 2*w/7+2
                kl=left((k,z),t0)
                if kl>w/7+2: continue
                lost=rate((k,z),t0)*aw*(1-min(1,FOC/n));br=min(h,max(0,oth/max(1,n-1)-pr/n*aw))
                c.append((lost,w,z,lost<=2*br))
            role=o0['role'];dur=(t-t0)/1000
            if role=='escort':
                ok=[y for y in c if y[3]];new=min(ok)[2] if ok else ('withheld (not worth it)' if c else 'nobody ready')
            else:
                b=max(f(u[1],u[2]) for u in U);p=pos(P['m']['Shaman-Elemental'],t0)
                rk=p and d2(*p,q[1],q[2])-4<=27 and left((k,'Shaman-Elemental'),t0)<=2
                w=far(P,t0+1000,o0['target_entry']);cm=w and w[1] and min(d2(q[1],q[2],u[1],u[2]) for u in w[0][7] if u[0]==q[0])>2
                off=f(q[1],q[2])+.25*n<b
                new='kept' if not off else 'withheld (it walks to the tank)' if cm else 'withheld (ranged kick reaches)' if rk else 'kept'
            R[role,s][new]+=1;sec[role,s,new]+=dur
            y0=d2(q[1],q[2],r[4],r[5]);a=[]
            for dt in(5,10):
                w=far(P,t0+dt*1000,o0['target_entry']);a.append(d2(w[1][1],w[1][2],w[0][4],w[0][5]) if w and w[1] else None)
            after[role,'moved to another or withheld' if new!=s and new!='kept' else 'same'].append((y0,*a))
print('recorded orders (rows: who held it) and who the new rule gives it to; dealer seconds')
for a,v in sorted(R.items()): print(a,sum(v.values()),{z:(c,'%.0f s'%sec[a+(z,)]) for z,c in v.most_common()})
for a,v in after.items(): print(a,len(v),'caster to tank, median yd at 0/5/10 s:',[round(S.median(y[i] for y in v if y[i] is not None),1) for i in range(3)])
# area share by order state, and the share if the changed orders had been spent on the stack
B=C.defaultdict(lambda:[0,0])
for kk,X in D['ours'].items():
    k=kk[1];P=PR[k]
    for s in AR:
        for sp,t,hit,al,dmg in batches(X,s):
            if not 8<=len(al)<=40: continue
            o=order(P['m'][s],t) if t>1e12 else None
            B[s,sp,'all'][0]+=len(hit);B[s,sp,'all'][1]+=len(al)
print()
