"""Atonement heal per damage hit by Atonement target-count band: ours (telemetry sqlite) or the reference (wcl-ref events --json).
Per isolated damage hit of the Discipline priest: the Atonement heals within 80 ms; N = distinct targets healed;
value = the most common heal amount (repeated at least twice, or the single heal at N<=2) over the damage amount."""
import sqlite3,sys,json,statistics as st,collections
def band(n): return '1-5' if n<=5 else ('6-8' if n<=8 else '9+')
def volleys_ours(db,enc):
    c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
    o,e=c.execute('select opened_ms,ended_ms from encounter where id=?',(enc,)).fetchone()
    name=c.execute("select name from encounter_player where encounter=? and spec=256",(enc,)).fetchone()[0]
    rows=[(t/1000,json.loads(p)) for t,p in c.execute("select t,payload from event where type='spellhit' and t between ? and ? and json_extract(payload,'$.caster')=?",(o,e,name))]
    dmg=[(t,p['spell'],p['amount']+p.get('absorbed',0)) for t,p in rows if p['kind'] in('dmg','periodic') and p['amount']>0]
    heal=[(t,p['victim'],p['amount']+p.get('absorbed',0)) for t,p in rows if p['spell']==81751]
    return name,dmg,heal
def volleys_ref(f,kill=0,src=None):
    k=json.load(open(f))['kills'][kill]; ev=k['events']
    src=src or next(e['source'] for e in ev if e['ability']==81751)
    dmg=[(e['t_s'],e['ability'],e['amount']) for e in ev if e['source']==src and e['type']=='damage' and e.get('amount',0)>0]
    heal=[(e['t_s'],e['target'],e['amount']) for e in ev if e['source']==src and e['type']=='heal' and e['ability']==81751]
    return src,dmg,heal
def measure(dmg,heal):
    dmg.sort(); heal.sort(); dt=[d[0] for d in dmg]; by=collections.defaultdict(list); bys=collections.defaultdict(list)
    import bisect
    for t,sp,a in dmg:
        i=bisect.bisect_left(dt,t-0.1); j=bisect.bisect_right(dt,t+0.1)
        if j-i>1: continue
        a0=bisect.bisect_left(heal,(t,)); hs=[]
        for h in heal[a0:]:
            if h[0]-t>0.08: break
            hs.append(h)
        if not hs: continue
        n=len({h[1] for h in hs}); am=[h[2] for h in hs if h[2]>0]
        if not am: continue
        m,cnt=collections.Counter(am).most_common(1)[0]
        if cnt<2 and n>2: continue
        by[band(n)].append(m/a); bys[(band(n),sp)].append(m/a)
    return by,bys
if __name__=='__main__':
    if sys.argv[1].endswith('.json'): who,d,h=volleys_ref(sys.argv[1])
    else: who,d,h=volleys_ours(sys.argv[1],int(sys.argv[2]))
    by,bys=measure(d,h)
    print(who)
    for b in ('1-5','6-8','9+'):
        v=by.get(b,[]); print(f"  N {b:4s} n {len(v):4d} median heal/damage {st.median(v):.3f}" if v else f"  N {b:4s} n 0")
    for (b,sp),v in sorted(bys.items()):
        if len(v)>=3: print(f"    N {b:4s} spell {sp:8d} n {len(v):3d} median {st.median(v):.3f}")
