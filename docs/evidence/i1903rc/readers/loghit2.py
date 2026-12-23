import sys,json,collections as C
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903rc/tree/docs/evidence/i1903qs/readers'); from refs_lib import *
runs=json.load(open('/home/accoleon/wowmidnight/stacks/active/i1903rc/tree/docs/evidence/i1903qs/readers/runs.json'))
def players(rf):
    for n,q in rf.pages.items():
        if "playerDetails(fightIDs: [%d])"%rf.fight in q and "dungeonPulls" in q:
            pd=wc.page(n)["data"]["reportData"]["report"]["playerDetails"]["data"]["playerDetails"]
            rf._players={p["id"]:dict(name=None,cls=p["type"],spec=(p["type"]+"-"+p["specs"][0]["spec"]).replace(" ","")) for l in pd.values() for p in l}
            for p in rf._players.values(): p["role"]=mc.wcllib.spec_role(p["spec"])
seen=C.Counter(); out=[]
for r in runs['runs']:
    rf=mc.resolve_ref(r,wc) if isinstance(r,str) else mc.RefFight(wc,r["code"],r["fight"],r["start"],r["end"],r["record"])
    if not isinstance(r,str): players(rf)
    pl=rf.players(); p=rf.record['pulls'][-1]; a,b=p['fight_start_s'],p['fight_end_s']; lv=rf.record['mythic_level']
    try: ev=rf.events('DamageTaken',lo_s=a,hi_s=b)
    except BaseException as x: print(rf.label,'no',x); continue
    for e in ev:
        t=rf.fs(e['timestamp'])
        if a<=t<=b and e.get('abilityGameID')==1242887 and e['type']=='damage':
            s=pl.get(e['targetID'],{}).get('spec','?').split('-')[1]
            bf=[x for x in e.get('buffs','').split('.') if x]
            out.append((rf.label,lv,round(t-a,1),s,e)); 
            if s=='Holy' or '-a' in sys.argv: print(rf.label[:6],lv,f"{t-a:6.1f} {s:10} unmit {e.get('unmitigatedAmount',0)/1e3:.0f} amount {e['amount']/1e3:.0f} abs {e.get('absorbed',0)/1e3:.0f} mitf {(e['amount']+e.get('absorbed',0)+e.get('overkill',0))/max(1,e.get('unmitigatedAmount',1)):.2f} hp {e.get('hitPoints',0)/1e3:.0f}/{e.get('maxHitPoints',0)/1e3:.0f} ok {e.get('overkill',0)} vers {e.get('versatility')} avo {e.get('avoidance')}",','.join(bf))
json.dump(out,open('/tmp/rc/loghits.json','w'))
