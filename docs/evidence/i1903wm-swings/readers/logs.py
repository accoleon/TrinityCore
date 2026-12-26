# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9"]
# ///
import sys, json, os, re, collections, importlib.machinery, importlib.util
sys.dont_write_bytecode = True
ROOT = "/home/accoleon/wowmidnight/tools/mplus-compare"; sys.path.insert(0, ROOT)
ld = importlib.machinery.SourceFileLoader("mplus_compare", ROOT + "/mplus-compare"); sp = importlib.util.spec_from_loader("mplus_compare", ld)
MC = importlib.util.module_from_spec(sp); sys.modules["mplus_compare"] = MC; ld.exec_module(MC)
D = "/home/accoleon/wowmidnight/docs/reference/mplus/den-of-nalorakk"
cache = MC.WclCache(MC.runtime_root() / "cache" / "warcraftlogs")
"""logs.py OUTDIR: per stored Den of Nalorakk log at +18 and above one JSON file: players, hits on them, stuns on creatures, casts."""
STUN={132168,132169,118905,408,1833,119381,179057,853,5211,20549,99,207167,221562,30283,2094,1776,6770,115078,31661,203123,163505,89766,24394,8122,5246,105421,118345,171017,91800,64044,217832,51514,118,2637,33786,710,6358,277787,200166,211881}
KNOCK={77505,51490,157375,61391,132469,51399,49576,108199,374776,105771,227847,7922}
import collections
os.makedirs(sys.argv[1],exist_ok=True)
for i in sorted(p[:-5] for p in os.listdir(D) if p[:-5].isdigit()):
    try:
        r=MC.resolve_ref(i,cache); lv=r.record['mythic_level']
    except (Exception,SystemExit): continue
    if lv<18: continue
    pl=r.players(); act,ab=r.master(); own=r.owner(); gid=lambda a: act.get(a,{}).get('gameID')
    hits=[]; mh=collections.defaultdict(list)
    for e in r.events("DamageTaken","Friendlies",check=False):
        if e.get('targetID') not in pl or e.get('sourceID') in pl or e.get('sourceID') in own or e['type']!='damage': continue
        w=e['targetID']
        if e.get('maxHitPoints') and e.get('resourceActor')==2: mh[w].append(e['maxHitPoints'])
        ht=e.get('hitType')
        hits.append([round(r.fs(e['timestamp']),3),gid(e.get('sourceID')) or 0,f"{e.get('sourceID')}.{e.get('sourceInstance',0)}",e['abilityGameID'],w,(e.get('amount') or 0)+(e.get('absorbed') or 0),e.get('amount') or 0,{1:'normal',2:'crit',7:'dodge',8:'parry',0:'miss',10:'immune',4:'block'}.get(ht,str(ht)),(e.get('maxHitPoints') if e.get('resourceActor')==2 else 0) or 0,(e.get('hitPoints') if e.get('resourceActor')==2 else 0) or 0,int(bool(e.get('tick'))),e.get('unmitigatedAmount') or 0])
    cc=[]
    for e in r.events("Debuffs","Enemies",check=False):
        a=e['abilityGameID']
        if a in STUN or a in KNOCK: cc.append([round(r.fs(e['timestamp']),3),e['type'],f"{e.get('targetID')}.{e.get('targetInstance',0)}",a,ab.get(a)])
    casts=[[round(r.fs(e['timestamp']),3),e['type'],e.get('sourceID'),e['abilityGameID'],f"{e.get('targetID')}.{e.get('targetInstance',0)}"] for e in r.events("Casts","Friendlies",check=False) if e.get('sourceID') in pl]
    ec=[[round(r.fs(e['timestamp']),3),e['type'],gid(e.get('sourceID')),f"{e.get('sourceID')}.{e.get('sourceInstance',0)}",e['abilityGameID'],f"{e.get('targetID')}.{e.get('targetInstance',0)}"] for e in r.events("Casts","Enemies",check=False)]
    bf=[[round(r.fs(e['timestamp']),3),e['type'],e.get('sourceID'),e.get('targetID'),e['abilityGameID']] for e in r.events("Buffs","Friendlies",check=False) if e['abilityGameID'] in (6940,642,1022,498,31821,204018)]
    died=[[round(r.fs(e['timestamp']),3),e.get('targetID')] for e in r.events("Deaths","Friendlies",check=False) if e.get('targetID') in pl]
    edied=[[round(r.fs(e['timestamp']),3),gid(e.get('targetID')),f"{e.get('targetID')}.{e.get('targetInstance',0)}"] for e in r.events("Deaths","Enemies",check=False)]
    json.dump(dict(side='log',key=i,level=lv,players={k:[v['spec'],v['role']] for k,v in pl.items()},maxhp={k:sorted(v)[len(v)//2] for k,v in mh.items()},hits=hits,cc=cc,casts=casts,ec=ec,buffs=bf,died=died,edied=edied,names={k:v.get('name') for k,v in act.items() if v.get('gameID')},ab={k:v for k,v in ab.items()},pos=r.positions()),open(f"{sys.argv[1]}/log-{i}.json","w"))
    print(i,lv,len(hits),len(cc),len(casts),len(ec),flush=True)
