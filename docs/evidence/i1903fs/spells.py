import pickle,collections,statistics as st
exec(open('/tmp/fs/casts.py').read().split("tab=coll")[0])
import json
NM=json.load(open('/home/accoleon/wowmidnight-runtime/cache/telemetry/spell-names.json')); 
def nm(s): 
    v=NM.get(str(s)); return (v if isinstance(v,str) else (v or {}).get('name') if isinstance(v,dict) else None) or N.get(s) or str(s)
rows=collections.defaultdict(lambda:collections.defaultdict(lambda:[0,0,0,0,[],[]])); T=collections.Counter()
for o in O:
    if o['mx']<7 or (o['set']=='ref' and o['label']!='+24'): continue
    k=key(o); l=loss5(o); hd=[t for t,m in o['dead'] if m==o['h']]; hd=hd[0] if hd else 1e9
    ok=[s<len(o['alive']) and o['alive'][s]>=7 and s<hd and l[s]>=3e5 for s in range(len(l))]; T[k]+=sum(ok)
    for s,tg,sp,e,ov,cr,per,hb,mx in o['heals']:
        i=int(s)
        if 0<=i<len(ok) and ok[i]:
            r=rows[(sp,per)][k]; r[0]+=1; r[1]+=e; r[2]+=ov; r[3]+=cr
            if not cr: r[4].append((e+ov)); 
            if hb is not None: r[5].append(hb)
print(T); K=['ref +24','ours']
print(f"{'heal':34s} events/min | eff k/s | raw k/s | over % | crit % | median non-crit k | median hp before   (ref / ours)")
for (sp,per),v in sorted(rows.items(),key=lambda x:-max(x[1][k][1]/T[k] for k in K))[:34]:
    g=lambda f:' / '.join(f(v[k],T[k]) for k in K)
    print(f"{nm(sp)[:22]:22s}{sp:8d}{' t' if per else '  '} ",g(lambda r,n:f'{60*r[0]/n:6.1f}'),'|',g(lambda r,n:f'{r[1]/n/1e3:5.1f}'),'|',g(lambda r,n:f'{(r[1]+r[2])/n/1e3:5.1f}'),'|',g(lambda r,n:f'{100*r[2]/max(1,r[1]+r[2]):3.0f}'),'|',g(lambda r,n:f'{100*r[3]/max(1,r[0]):3.0f}'),'|',g(lambda r,n:f'{st.median(r[4])/1e3 if r[4] else 0:6.1f}'),'|',g(lambda r,n:f'{100*st.median(r[5]) if r[5] else 0:3.0f}'))
print('all',{k:(round(sum(v[k][1] for v in rows.values())/T[k]/1e3),round(sum(v[k][1]+v[k][2] for v in rows.values())/T[k]/1e3)) for k in K})
