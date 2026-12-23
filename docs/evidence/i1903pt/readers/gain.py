# area casts on packs: creatures struck a cast over the living ones, recorded, and with the new orders: a cast during an escort or guard that
# goes to another member or is withheld, or of the Elemental's own escort (it strikes the pack), counts the share of the spec's casts under no such order
from plib import *
import re,io,contextlib
src=open('/tmp/pt/replay.py').read().split("print('recorded orders")[0]
CH={}
src=src.replace("            R[role,s][new]+=1;","            CH[k,s,o0['order_id']]=(role,new);R[role,s][new]+=1;")
exec(src)
for lo,hi in((8,12),(13,18),(8,40)):
    print('living creatures',lo,'to',hi)
    A=C.defaultdict(lambda:[0,0,0,0]);base=C.defaultdict(lambda:[0,0]);rows=[]
    for kk,X in D['ours'].items():
        k=kk[1];P=PR[k]
        for s in AR:
            m=P['m'][s]
            for sp,t,hit,al,dmg in batches(X,s):
                if not lo<=len(al)<=hi: continue
                ms=t*1000+m['B'];o=order(m,ms);h=o and CH.get((k,s,o[1]['order_id']))
                role=o[1]['role'] if o else 'none'
                if role not in('escort','guard'): base[s,sp][0]+=len(hit);base[s,sp][1]+=len(al)
                rows.append((s,sp,len(hit),len(al),dmg,h,role))
    dl=C.defaultdict(lambda:[0,0])
    for s,sp,h,a,dmg,ch,role in rows:
        b=base[s,sp][0]/max(1,base[s,sp][1]);new=h
        if ch and ((ch[1] not in(s,'kept')) or (s=='Shaman-Elemental' and ch[0]=='escort')): new=max(h,b*a)
        A[s,sp][0]+=1;A[s,sp][1]+=h;A[s,sp][2]+=new;A[s,sp][3]+=a
        dl[s][0]+=dmg;dl[s][1]+=min(dmg/h*new,5*dmg)
    for (s,sp),v in sorted(A.items()):
        if v[0]>=20: print('  %-18s %7d casts %5d share before %.3f after %.3f'%(s,sp,v[0],v[1]/v[3],v[2]/v[3]))
    for s,v in dl.items(): print('  %-18s area damage %+.1f %%'%(s,100*(v[1]/v[0]-1)))
