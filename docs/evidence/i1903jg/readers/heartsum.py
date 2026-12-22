"""heartsum.py DB:RUN SUFFIX..: one line a party: seconds of each part of the stretch (walk to pack 23, 23, 24, 25, 26, 27+28, to Nanea, Nanea, to Nalorakk), deaths by part and killing spell, wipes; then the pooled deaths"""
import sys; from heart import *
ORD=[23,24,25,26,27,29]; pool=C.Counter(); poolr=C.Counter()
for s in sys.argv[2:]:
    try: P=party(s)
    except StopIteration: print(s,'key not running'); continue
    if not P: print(s,'no kill of the Sentinel'); continue
    R=rows(P,['damage','pull','death','wipe']); sp={}; ct={}
    for t,m,f,ty,d,x,y in R:
        if f=='pull' and ty=='engaged' and d.get('guid'): sp[d['guid']]=d.get('spawn_id')
        if f=='damage' and ty in('done','white','pet_white','taken'):
            u=d.get('source_guid' if ty=='taken' else 'target_guid') or ''; e=d.get('source_entry' if ty=='taken' else 'target_entry')
            if e in NM and e!=272074: z=ct.setdefault(u,[t,t]); z[1]=t
    seg={}
    for u,(a,b) in ct.items():
        p=PK.get(sp.get(u)); p=27 if p==28 else p
        if p: q=seg.setdefault(p,[a,b]); q[0]=min(q[0],a); q[1]=max(q[1],b)
    out=[]; last=0
    for p in ORD:
        if p in seg: a,b=seg[p]; out.append(f"{p}:{a-last:+.0f}/{b-a:.0f}"); last=max(last,b)
        else: out.append(f'{p}:-')
    n=(P['end']-P['T'])/1000; w=[t for t,m,f,ty,d,x,y in R if f=='wipe' and d.get('result')=='detected']
    D=[]
    for t,m,f,ty,d,x,y in R:
        if f=='death' and ty=='died':
            h=C.Counter(); mx=1
            for u,_,ff,tt,v,_,_ in R:
                if ff=='damage' and tt=='taken' and t-6<=u<=t+.3 and _==_ and v.get('max_hp') and _ is not None or False: pass
            v=[v for u,mm,ff,tt,v,_,_ in R if ff=='damage' and tt=='taken' and mm==m and t-1.5<=u<=t+.3]
            k=v[-1]['spell'] if v else d.get('killer_entry'); kk=next((z['spell'] for z in v if z.get('killed')),k)
            part=max([p for p in seg if seg[p][0]<=t] or [0]); D.append(f'{t:.0f}{m[0]}:{kk}@{part}'); pool[kk]+=1; poolr[part]+=1
    print(f"{s} +{P['lv']} "+' '.join(out)+f" | Nalorakk {'+%.0f'%n if P['na'] else 'no (%.0f s read)'%n} | deaths {len(D)} wipes {[round(x) for x in w]} | "+' '.join(D))
print('deaths by killing spell',dict(pool.most_common())); print('deaths by pack',dict(sorted(poolr.items())))
