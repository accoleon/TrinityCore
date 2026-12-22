"""Purifying Brew, Celestial Infusion, Black Ox Brew, Fortifying Brew and Touch of Death: casts a minute of combat, reference against an archive."""
import importlib.machinery, importlib.util, sys, sqlite3, json, statistics as st
from collections import Counter, defaultdict
loader = importlib.machinery.SourceFileLoader("mpc", "/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare")
spec = importlib.util.spec_from_loader("mpc", loader); mpc = importlib.util.module_from_spec(spec); sys.modules["mpc"] = mpc
loader.exec_module(mpc)
W={119582:'Purifying Brew',1241059:'Celestial Infusion',115399:'Black Ox Brew',115203:'Fortifying Brew',322109:'Touch of Death',121253:'Keg Smash',100780:'Tiger Palm',205523:'Blackout Kick',115181:'Breath of Fire',123986:'Chi Burst',322101:'Expel Harm'}
ref = mpc.resolve_ref("26582959", mpc.WclCache(mpc.runtime_root() / "cache" / "warcraftlogs"))
tank=[a for a,p in ref.players().items() if p["spec"]=="Monk-Brewmaster"][0]
hi=float(sys.argv[3]) if len(sys.argv)>3 else 1646
dmg=[e for e in mpc.ref_damage_events(ref,0,hi) if e.get('sourceID')==tank]
secs=len({int(ref.fs(e['timestamp'])) for e in dmg})
ca=Counter(); T=defaultdict(list)
for e in ref.events("Casts",lo_s=0,hi_s=hi):
    if e.get('sourceID')==tank and e['type']=='cast' and e['abilityGameID'] in W: ca[e['abilityGameID']]+=1; T[e['abilityGameID']].append(round(ref.fs(e['timestamp'])))
c=sqlite3.connect(sys.argv[1]); run=int(sys.argv[2]); o=Counter(); os=0
for (n,) in c.execute("select distinct name from e where run_id=? and name like 'Viadok%'",(run,)).fetchall():
    s=set()
    for t,ty,p in c.execute("select t,type,payload from e where run_id=? and name=?",(run,n)):
        if ty in('done','white'): s.add(t//1000)
        if ty in('cast_verified','cast_unverified'):
            q=json.loads(p).get('spell')
            if q in W: o[q]+=1
    os+=len(s)
print(f"reference {secs} damage seconds, ours {os}")
for k,v in W.items(): print(f"{v:20} ref {60*ca[k]/secs:6.2f}/min  ours {60*o[k]/os:6.2f}/min")
print('reference Touch of Death at',T[322109])
