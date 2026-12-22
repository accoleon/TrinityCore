"""Effigies the tank stayed away from: the age of the last stand, whether a chain ran, the Spirit's state; the refusals of orders by range (distance, repeats);
casts finished after every Spirit of the pull died; refusal counts of the stand lane."""
import sqlite3,json,collections,pickle,bisect,math
from table import O,R,md,pc
rows={(r['d'],r['k'],r['guid'],r['ts']):seq for r,seq in pickle.load(open('../scratch/rows.pkl','rb'))}
age=collections.Counter();ref=collections.Counter();yd=[];hist=collections.Counter();aft=collections.Counter();sw=collections.Counter()
for d,o in O.items():
    c=sqlite3.connect(f'../scratch/{d}.sqlite'); St=collections.defaultdict(list)
    for r,g,ty,t,p in c.execute("select run_id,b.name,type,t,payload from event e join bot b using(guid) where subsystem='Group' and feature='pull' and type in('stand_pack','stand','chain') order by t"):
        p=json.loads(p); k=(r,g[-2:])
        if ty=='stand_pack' and p['stand']: St[k].append((t-int(p['s']*1000),t))
        elif ty=='stand':
            if p['result'] in('compact_none','ground_none'):
                for q in('ground','hazard','healer','unengaged','drift'): ref[(p['result'],q)]+=p.get(q,0)
    track=collections.defaultdict(list)
    for k,v in o['other'].items():
        for t,g,e,gg,a,kl,x,y in v: track[(k[0],g)].append((t,x,y))
    for v in track.values(): v.sort()
    for r in R:
        if r['d']!=d: continue
        seq=rows.get((d,r['k'],r['guid'],r['ts'])); 
        if not seq: continue
        n=collections.Counter()
        for t,b,p in r['ords']:
            if p['state']=='refused' and p['reason']=='range':
                n[b]+=1; v=track[(r['k'][0],b)]; i=bisect.bisect_left(v,(t,)); q=[z for z in v[max(0,i-1):i+1] if abs(z[0]-t)<4000 and z[1] is not None]
                if q and r['pos']: yd.append(math.hypot(q[0][1]-r['pos'][0],q[0][2]-r['pos'][1]))
        for b,m in n.items(): hist[min(m,10)]+=1
        sp=[t for t,g in o['sdead'].get(r['k'],[]) if t>r['ts']-1000]; last=max([t for t,g,*_ in o['SB'].get(r['k'],[]) if t<=r['end']] or [0])
        for x in r['c']:
            s=int((x-r['ts'])//1000)
            if s<len(seq) and not seq[s][0].startswith('party dead'): aft['after a Spirit death' if [q for q in sp if q<x] else 'no Spirit death yet']+=1
        live=[s for s in seq if not s[0].startswith('party dead')]
        if len(live)<9: continue
        dl=[q[3] for q in seq[8:16] if q[3] is not None]
        if not dl or md(dl)<=8: continue
        v=[a for a,t in St.get(r['k'],[]) if a<=r['ts']+12000]
        a=(r['ts']-max(v))/1000 if v else None
        age['never a stand' if a is None else '<0' if a<0 else '0-48' if a<48 else '48-60' if a<60 else '60-150' if a<150 else '>150']+=1
print('away Effigies by age of the last stand at their summon, s',age.most_common()); print('stand lane refusals per candidate',ref)
print('range refusals: distance of the bot',len(yd),'median',md(yd),'p10',pc(yd,.1),'p90',pc(yd,.9),'under 40 yd',sum(q<40 for q in yd),'; per bot and Effigy',sorted(hist.items()))
print('finished casts with 2+ members alive:',aft)
