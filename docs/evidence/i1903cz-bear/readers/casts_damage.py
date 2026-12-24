"""casts_damage.py ARCHIVE LO HI: the bear's casts a minute and each specialization's damage, each log and key. Run: uv run --with click."""
import sys
arch=sys.argv[1]; lo,hi=float(sys.argv[2]),float(sys.argv[3]); sys.argv=['b',arch,'none']
BEAR=str(__import__("pathlib").Path(__file__).with_name("bear.py"))
src=open(str(__import__('pathlib').Path(__file__).with_name('bear.py'))).read().replace("fit() if ARGV[1]=='fit' else main()","").replace("Path(__file__).resolve().parents[4]","Path(BEAR).resolve().parents[4]")
exec(src)
o=mc.Ours(arch); m=(hi-lo)/60
N={77758:'Thrash',33917:'Mangle',8921:'Moonfire',213771:'Swipe',213764:'Swipe',6807:'Maul',192081:'Ironfur',22842:'FR',106839:'Skull',2908:'Soothe',204066:'LB',102558:'Inc'}
def line(n,casts,d): 
    c=C.Counter(N.get(s,s) for t,s in casts if lo<=t<hi); print('==',n,{k:round(v/m,1) for k,v in c.most_common(10)},'| spec damage M',{k:round(v/1e6) for k,v in d.most_common(6)})
for l,rid in LOGS.items():
    r=mc.resolve_ref(rid,mc.WclCache(mc.runtime_root()/'cache'/'warcraftlogs')); a=r.master()[0]; T=r.by_role('tank')[0]; own=r.owner(); d=C.Counter()
    for e in mc.ref_damage_events(r,0,hi):
        t=r.fs(e['timestamp'])
        if e['type']=='damage' and lo<=t<hi: d[(a.get(own.get(e.get('sourceID'),e.get('sourceID'))) or {}).get('subType')]+=e.get('amount',0)+e.get('absorbed',0)
    line('log '+rid,[(t,s) for t,s,*_ in mc.ref_player_casts(r,None,None,300).get(T,[])],d)
for P in o.parties(24):
    d=C.Counter()
    for t,g,x in P.db.rows(list(P.members),'damage','done',P.start+int(lo*1000),P.start+int(hi*1000),P.run):
        if x.get('target_entry'): d[P.members[g]['spec']]+=x.get('amount') or 0
    T=P.tank(); line(f'key {P.instance}',[((t-P.start)/1000,s) for t,s,*_ in mc.dedupe_casts(mc.our_casts(P,T,P.start,P.start+int(hi*1000),('rotation','heal','cooldown','kick','chain')))],d)
