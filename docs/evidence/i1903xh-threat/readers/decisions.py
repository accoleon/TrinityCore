"""decisions.py FILE.sqlite...: the threat decisions of a round: casts kept off by kind, what was cast instead and how soon, attacks turned aside, creatures that left the tank all the same and
what the cast before was expected to add, per minute of fight of a dealer."""
import collections as C,json,pathlib,sqlite3,sys
q=lambda v,f=.5:sorted(v)[min(len(v)-1,int(f*len(v)))] if v else float('nan')
for f in sys.argv[1:]:
    c=sqlite3.connect(f'file:{f}?mode=ro',uri=True);R=C.defaultdict(list)
    for t,g,ty,p in c.execute("select t,guid,type,payload from event_row where feature='target' and type in('threat_kept','threat_instead','threat_aside','threat_turned','threat_handed','threat_hold','left_to_tank','heal_waits') order by t"): R[ty].append((t,g,json.loads(p)))
    spec={g:s for g,s in c.execute('select guid,spec from keystone_member')};N=c.execute('select count(*) from keystone_run').fetchone()[0]
    print(f"== {pathlib.Path(f).stem}: {N} keys |",', '.join(f'{k} {len(v)}' for k,v in R.items()))
    K=R['threat_kept']
    if K:
        print('  kept, by kind',dict(C.Counter(d['kind'] for _,_,d in K)),'by spec',dict(C.Counter(spec.get(g) for _,g,_ in K)));print('  kept with no threat of the tank at all',sum(d['tank']<=0 for *_,d in K),'| adds over room p50',round(q([d['adds']/max(1,d['room']) for *_,d in K if d['room']>0]),2),'| creatures turned p50/p90',q([d['turned'] for *_,d in K]),q([d['turned'] for *_,d in K],.9),'| blows p50',round(q([d['blow_share'] for *_,d in K]),2))
        print('  by creature',C.Counter(d['target'] for *_,d in K).most_common(6),'by spell',C.Counter((spec.get(g),d['spell']) for _,g,d in K).most_common(10))
    I=R['threat_instead']
    if I: print('  instead: on the same target',sum(d['same_target'] for *_,d in I),'on another',sum(not d['same_target'] for *_,d in I),'after ms p50/p90',q([d['after_ms'] for *_,d in I]),q([d['after_ms'] for *_,d in I],.9))
    T=R['threat_turned']
    if T:
        print('  left the tank for a member',len(T),'by spec',dict(C.Counter(spec.get(g) for _,g,_ in T)),'| tank had no threat',sum(d['tank']<=0 for *_,d in T),'| a cast at that creature within 2 s',sum(d['on_struck'] for *_,d in T),'| threat over the tank\'s p50',round(q([d['mine']/max(1,d['tank']) for *_,d in T]),2))
        print('  turned: added in fact over foreseen, casts at the creature p50',round(q([d['mine']/max(1,d['foreseen']) for *_,d in T if d['on_struck']]),2),'| spells',C.Counter((spec.get(g),d['spell']) for _,g,d in T).most_common(10))
