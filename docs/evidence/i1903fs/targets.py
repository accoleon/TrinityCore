import pickle,collections,bisect
exec(open('/tmp/fs/spells.py').read().split("rows=coll")[0])
def at(v,t):
    i=bisect.bisect_left(v,(t-.02,)) -1
    return v[i][1] if i>=0 else 1.
R=collections.defaultdict(collections.Counter); D=collections.defaultdict(list); ev=collections.defaultdict(list)
for o in O:
    if o['set']=='ref' and o['label']!='+24': continue
    k=key(o); g=collections.defaultdict(list)
    for s,tg,sp,e,ov,cr,per,hb,mx in o['heals']:
        if sp in(52042,1267745,458357,1268684,382311,462425,1064,382024,73921,61295,77472) and not (sp==61295 and per): g[sp].append((s,tg,e,ov))
    for sp,v in g.items():
        v.sort(); i=0
        while i<len(v):
            j=i+1
            while j<len(v) and v[j][0]-v[i][0]<(.02 if sp not in(1064,) else .02) and v[j][1] not in [x[1] for x in v[i:j]]: j+=1
            t=v[i][0]; dead={m for s,m in o['dead'] if s<t}
            H={m:at(o['hp'].get(m,[]),t) for m in o['role'] if m not in dead}; H={m:x for m,x in H.items() if x>0}
            lowv=sorted(H.values())
            if len(H)>=4 and lowv[0]<.85 and lowv[1]>lowv[0]+.05 and v[i][1] in H:
                n=j-i; R[sp,k]['n']+=1; R[sp,k]['targets']+=n
                m=min(H,key=H.get); R[sp,k]['low hit']+=m in [x[1] for x in v[i:j]]
                R[sp,k]['first low']+=v[i][1]==m
                R[sp,k]['full']+=sum(H.get(x[1],1)>=.99 for x in v[i:j])
            i=j
print('one member below 85% and 5 points under the next; share of casts or ticks whose targets include it / whose first target it is; targets each; share of targets at 99%+')
for sp in(52042,1267745,458357,1268684,382311,462425,1064,77472,61295,73921,382024):
    print(f'{nm(sp)[:22]:22s}{sp:8d}',' | '.join(f"{k}: n {r['n']:5d} {100*r['low hit']/max(1,r['n']):4.0f}% /{100*r['first low']/max(1,r['n']):4.0f}% x{r['targets']/max(1,r['n']):.2f} full {100*r['full']/max(1,r['targets']):3.0f}%" for k in('ref +24','ours') for r in [R[sp,k]]))
