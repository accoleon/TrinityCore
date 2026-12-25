#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9", "psutil>=7.2,<8"]
# ///
"""The second each key reaches a gather, a stretch and a boss, and kills it, beside its log: times.py DEATHS.json"""
import sys, json, importlib.machinery, importlib.util
L=importlib.machinery.SourceFileLoader('mprun','/home/accoleon/wowmidnight/tools/mplus-run/mplus-run'); m=importlib.util.module_from_spec(importlib.util.spec_from_loader('mprun',L)); sys.modules['mprun']=m; L.exec_module(m)
dun=m.Dungeon(m.DUNGEONS/'den-of-nalorakk.toml'); boss={p['name'] for p in dun.places if p.get('boss')}; refs={}
def log(ref):
    if ref not in refs:
        r=m.mpc.resolve_ref(ref,m.mpc.WclCache(m.mpc.runtime_root()/'cache'/'warcraftlogs')); d,t,side=m.places.log_side(m.mpc,dun,r)
        refs[ref]=m.places.place_bounds(dun.places,side,{p['boss'] for p in dun.places if p.get('boss')},log=ref)
    return refs[ref]
OWN={'blood':'24953478'}
rows=json.load(open(sys.argv[1])); rows.sort(key=lambda k:(k['route'],k['key']))
for route in dict.fromkeys(k['route'] for k in rows):
    ks=[k for k in rows if k['route']==route]; ref=OWN.get(route,route.removeprefix('log-')); lb={n:(a,b) for n,a,b in log(ref)}
    print(f"\n{route} beside log {ref}: second of the clock (seconds behind the log)\n{'':28s}{'log':>7s}"+''.join(f"{k['key'].split()[0][-4:]:>13s}" for k in ks))
    def line(name,f):
        L=f(lb); vals=[f({n:(a,b) for n,a,b in k['bounds']}) for k in ks]
        print(f"{name:28s}{L:7.0f}" if L is not None else f"{name:28s}{'-':>7s}",end=''); print(''.join(f"{v:7.0f} ({v-L:+4.0f})" if v is not None and L is not None else f"{'-':>13s}" for v in vals))
    for n,_,_ in log(ref):
        if n=='start': continue
        line(n+(' begins' if n in boss else ''),lambda b,n=n:b[n][0])
        if n in boss: line(n+' killed',lambda b,n=n:b[n][1])
