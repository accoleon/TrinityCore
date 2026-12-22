"""Harmonic Surge 1271011: triggers a minute, enemies struck and damage a trigger, reference against an archive."""
import importlib.machinery, importlib.util, sys, sqlite3, json
from collections import defaultdict
loader = importlib.machinery.SourceFileLoader("mpc", "/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare")
spec = importlib.util.spec_from_loader("mpc", loader); mpc = importlib.util.module_from_spec(spec); sys.modules["mpc"] = mpc
loader.exec_module(mpc)
ref = mpc.resolve_ref("26582959", mpc.WclCache(mpc.runtime_root() / "cache" / "warcraftlogs"))
tank=[a for a,p in ref.players().items() if p["spec"]=="Monk-Brewmaster"][0]
ev=[(ref.fs(e['timestamp']),e['abilityGameID'],e['amount']+e.get('absorbed',0)) for e in mpc.ref_damage_events(ref,0,1646) if e.get('sourceID')==tank]
def rep(n,sets):
    secs=trig=hits=0; dmg=0
    for ev in sets:
        secs+=len({int(t) for t,_,_ in ev}); last=-9
        for t,s,a in sorted(ev):
            if s!=1271011: continue
            if t-last>0.4: trig+=1; last=t
            hits+=1; dmg+=a
    print(f"{n}: {trig} triggers in {secs} damage seconds = {60*trig/secs:.2f}/min, {hits/max(trig,1):.1f} enemies, {dmg/max(trig,1)/1e3:.0f}k a trigger, {dmg/max(hits,1)/1e3:.1f}k a hit, {dmg/secs/1e3:.1f}k a second")
rep('reference',[ev])
for db,run in (('df.sqlite',3),('dg.sqlite',6)):
    c=sqlite3.connect(db); S=[]
    for (n,) in c.execute("select distinct name from e where run_id=? and name like 'Viadok%'",(run,)).fetchall():
        S.append([(t/1000,json.loads(p)['spell'],json.loads(p)['amount']) for t,p in c.execute("select t,payload from e where run_id=? and name=? and type='done' and feature='damage'",(run,n))])
    rep(f'i1903{db[:2]} run {run}',S)
