"""ourspread.py DB:RUN ...: the same table as refspread.py for our parties: single-target casts (`rotation.cast_verified`) by the creature they name while the
party has a Spirit of Hunger in the fight, and the visits to an effigy as ordered."""
import sys,sqlite3,json,collections as C,statistics as S
sys.path.insert(0,__import__('os').path.join(__import__('os').path.dirname(__import__('os').path.abspath(__file__)),'../../i1903mp/readers')); from orders import load
ST={12294,7384,163201,281000,1464,167105,772,196819,53,185438,1943,280719,426591,200758,188196,188443,51505,8042,117014,188389,452201,114074,193315,2098,315341,8676,5221,1822,1079,22568,274837}
NM={245855:'Spirit',245567:'Effigy',241814:'Tender'}; SP={71:'Warrior-Arms',261:'Rogue-Subtlety',262:'Shaman-Elemental',260:'Rogue-Outlaw',103:'Druid-Feral'}
for a in sys.argv[1:]:
    path,runs=a.split(':'); db=sqlite3.connect(f'file:{path}?immutable=1',uri=True)
    spec=dict(db.execute('select guid,max(spec) from encounter_player where spec>0 group by 1')); n,O=load(a)
    mem=C.defaultdict(set)
    for o in O: mem[o['run'],o['party']].add(o['bot'])
    # Spirit life: first to last order or damage of any member on one
    dm=C.defaultdict(list)
    for r,t,g in db.execute(f"select run_id,t,guid from event where run_id in ({runs}) and map=2825 and subsystem='Combat' and feature='damage' and type='done' and payload like '%\"target_entry\":245855%'"): dm[r,g].append(t)
    casts=C.defaultdict(list)
    for r,t,g,p in db.execute(f"select run_id,t,guid,payload from event where run_id in ({runs}) and map=2825 and feature='rotation' and type='cast_verified'"):
        q=json.loads(p)
        if q['spell'] in ST and q['target_entry']: casts[r,g].append((t,NM.get(q['target_entry'],'other')))
    sh=C.defaultdict(C.Counter); roles=C.defaultdict(C.Counter); tot=C.Counter()
    for (r,pt),bots in mem.items():
        ts=sorted(t for b in bots for t in dm.get((r,b),[])); sp=[]
        for t in ts:
            if sp and t-sp[-1][1]<4000: sp[-1][1]=t
            else: sp.append([t,t])
        for b in bots:
            s=SP.get(spec.get(b))
            if not s: continue
            for lo,hi in sp:
                for t,w in casts.get((r,b),[]):
                    if lo<=t<=hi: sh[s][w]+=1
                for o in O:
                    if o['run']==r and o['bot']==b and o['end'] and o['end']>lo and o['t0']<hi: roles[s][NM.get(o['entry'],'other')+' '+o['role']]+=(min(hi,o['end'])-max(lo,o['t0']))/1000
                tot[s]+=(hi-lo)/1000
    print(n)
    for s,c in sorted(sh.items(),key=lambda x:-sum(x[1].values())):
        t=sum(c.values()); print(f'  {s:18} n {t:4} '+' '.join(f'{k} {100*v/t:.0f}%' for k,v in c.most_common()),'| ordered share of time: '+' '.join(f'{k} {100*v/tot[s]:.0f}%' for k,v in roles[s].most_common(6)))
