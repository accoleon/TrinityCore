"""What the tank's stand lane did about each Effigy: per +24 Effigy that lived past 10 s, or finished a cast while 2+ members lived - the lane's state at its
summon and in the 12 s after (gate, anchor, stack point), and the distance to the tank."""
import sqlite3,json,collections,pickle,bisect,math
from table import O,R,md,pc
rows={(r['d'],r['k'],r['guid'],r['ts']):seq for r,seq in pickle.load(open('../scratch/rows.pkl','rb'))}
out=collections.Counter();gates=collections.Counter();blk=collections.Counter();res=collections.Counter()
for d,o in O.items():
    c=sqlite3.connect(f'../scratch/{d}.sqlite'); P=collections.defaultdict(list); S=collections.defaultdict(list)
    gi={}
    for r,g,ty,t,p in c.execute("select run_id,b.name,type,t,payload from event e join bot b using(guid) where subsystem='Group' and feature='pull' and type in('stand_pack','stand') order by t"):
        p=json.loads(p); (P if ty=='stand_pack' else S)[(r,g[-2:])].append((t,p))
    for r in R:
        if r['d']!=d: continue
        seq=rows.get((d,r['k'],r['guid'],r['ts']))
        if not seq: continue
        live=[s for s in seq if not s[0].startswith('party dead')]
        if len(live)<9: continue
        v=P.get(r['k'],[]); w=[p for t,p in v if r['ts']-300<=t<=r['ts']+12000]; s=[p['result'] for t,p in S.get(r['k'],[]) if r['ts']-300<=t<=r['ts']+12000]
        d0=next((q[3] for q in seq if q[3] is not None),None); dlate=[q[3] for q in seq[8:16] if q[3] is not None]
        near='tank within 8 yd at 8-15 s' if dlate and md(dlate)<=8 else 'tank farther than 8 yd at 8-15 s' if dlate else 'tank unknown'
        lane='no stand row (no gather)' if not w else 'stand' if any(p['stand'] for p in w) else 'gather, before the stand'
        out[(near,lane,'killed by 12 s' if r['killed'] and r['life']<=12 else 'later or never')]+=1
        if near.startswith('tank farther'):
            for q in set(s) or {'none'}: res[(lane,q)]+=1
            for q in collections.Counter(p['gate'] for p in w if p['stand']).most_common(2): gates[q[0]]+=1
for a,b in sorted(out.items(),key=lambda z:-z[1]): print(b,a)
print('stand lane results while the tank stayed away',res.most_common(20)); print('gates',gates.most_common(20))
