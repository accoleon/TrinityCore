#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9", "psutil>=7.2,<8"]
# ///
import sys, importlib.machinery, importlib.util, math, collections,re,glob,os
L=importlib.machinery.SourceFileLoader('mprun','/home/accoleon/wowmidnight/tools/mplus-run/mplus-run'); m=importlib.util.module_from_spec(importlib.util.spec_from_loader('mprun',L)); sys.modules['mprun']=m; L.exec_module(m)
S=1309919
W=m.mpc.WclCache(m.mpc.runtime_root()/'cache'/'warcraftlogs')
runs=sorted(os.path.basename(p)[:-5] for p in glob.glob('/home/accoleon/wowmidnight/docs/reference/mplus/den-of-nalorakk/*.json'))
print(len(runs),'stored')
tot=collections.Counter()
for ref in runs:
    try: r=W and m.mpc.resolve_ref(ref,W); P=r.players(); act,ab=r.master()
    except BaseException as e: print(ref,'ERR',str(e)[:90]); continue
    types=collections.Counter()
    for n,q in r.pages.items():
        t=re.search(r'dataType: ?(\w+)',q); h=re.search(r'hostilityType: ?(\w+)',q)
        if t: types[(t[1],h[1] if h else '')]+=1
    out={}
    for dt,h in (('Casts','Enemies'),('Interrupts','Friendlies'),('Debuffs','Friendlies')):
        try: ev=r.events(dt,h,extra_ok=True,check=False)
        except BaseException as e: out[dt]=str(e)[:60]; continue
        if dt=='Casts': out[dt]=[(round(r.fs(e['timestamp']),1),e['type'],e.get('sourceInstance',1)) for e in ev if e.get('abilityGameID')==S]
        elif dt=='Interrupts': out[dt]=[(round(r.fs(e['timestamp']),1),P.get(e.get('sourceID'),{}).get('spec'),ab.get(e.get('abilityGameID')) ) for e in ev if e.get('extraAbilityGameID')==S]
        else: out[dt]=[(round(r.fs(e['timestamp']),1),e['type'],e.get('targetID'),e.get('stack')) for e in ev if e.get('abilityGameID')==S]
    c=out['Casts']; 
    if isinstance(c,str): print(ref,c,dict(types)); continue
    b=[x for x in c if x[1]=='begincast']; f=[x for x in c if x[1]=='cast']; i=out['Interrupts']; d=out['Debuffs']
    tot['begin']+=len(b);tot['cast']+=len(f);tot['int']+=len(i) if not isinstance(i,str) else 0; tot['refs']+=bool(c)
    print(ref,'begin',len(b),'landed',len(f),[x[0] for x in f],'int',len(i) if not isinstance(i,str) else i,'debuffs',(len(d),[x for x in d if x[3]][:8]) if not isinstance(d,str) else d, 'types' if ref==runs[0] else '', dict(types) if ref==runs[0] else '')
print(tot)
