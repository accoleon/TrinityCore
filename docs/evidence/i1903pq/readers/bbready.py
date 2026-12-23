"""Ours: at the tank's stand openings, seconds from the first creature at the tank (its swings begin or 5+ living in fight) to first Blood Boil / DnD, and casts between."""
import pickle,glob,collections as C,statistics as st
out=C.defaultdict(list); seq=C.Counter()
for f in sorted(glob.glob('pk/*/*.pkl')):
    P=pickle.load(open(f,'rb')); m=P['mem']; ev=P['ev']; dd=C.Counter(e[1] for e in ev if (e[2],e[3])==('damage','done'))
    T=max([g for g in m if m[g] in('Blood','Brewmaster')],key=lambda g:dd[g])
    if m[T]!='Blood': continue
    sw=[(e[0],e[4]['source_guid'][-4:]) for e in ev if e[1]==T and (e[2],e[3])==('damage','taken') and e[4].get('spell') in(0,1246847)]
    ca=[(e[0]-e[4].get('read_ms',300)/1000,e[4]['spell'],e[4].get('runes_before'),e[4].get('power_before')) for e in ev if e[1]==T and e[2]=='rotation' and e[3] in('cast_verified','cast_unverified')]
    B=[(a[1],a[2]) for a in P['enc']]
    last=-99; seen={}
    for t,c in sw:
        if any(a<=t<=(b or a+400) for a,b in B): continue
        new=[x for x in seen if t-3<seen[x]<=t]; seen.setdefault(c,t)
        if len([x for x in seen if t-3<seen[x]<=t])>=4 and t-last>20:
            last=t; a=min(seen[x] for x in seen if t-3<seen[x]<=t)
            q=[x for x in ca if a-2<=x[0]<=a+8]; 
            for s,n in((50842,'BB'),(43265,'DnD')):
                h=[x[0]-a for x in q if x[1]==s]; out[n].append(min(h) if h else 9)
            for x in q:
                if x[0]<=a+min([y[0]-a for y in q if y[1]==50842] or [8]): seq[x[1]]+=1
            out['row'].append((f[-9:-4],round(a,1),[(round(x[0]-a,1),x[1],x[2],(x[3] or 0)) for x in q]))
for n in('BB','DnD'): v=sorted(out[n]); print(n,len(v),[round(v[int(len(v)*q)],1) for q in(.1,.25,.5,.75,.9)])
print(seq.most_common(15))
for r in out['row'][::4]: print(r)
