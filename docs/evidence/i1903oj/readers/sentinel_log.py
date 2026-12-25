#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9", "psutil>=7.2,<8"]
# ///
"""The +20 logs in one place of the dungeon: seconds, spells taken (hits, damage before absorbs). sentinel_log.py PLACE"""
import sys, importlib.machinery, importlib.util
from collections import Counter
L=importlib.machinery.SourceFileLoader('mprun','/home/accoleon/wowmidnight/tools/mplus-run/mplus-run'); m=importlib.util.module_from_spec(importlib.util.spec_from_loader('mprun',L)); sys.modules['mprun']=m; L.exec_module(m)
dun=m.Dungeon(m.DUNGEONS/'den-of-nalorakk.toml')
for ref in ('22537757','23320902','23351536','24460440','24953478','27648502','27677950'):
    r=m.mpc.resolve_ref(ref,m.mpc.WclCache(m.mpc.runtime_root()/'cache'/'warcraftlogs')); P=r.players(); d,taken,side=m.places.log_side(m.mpc,dun,r)
    B=m.places.place_bounds(dun.places,side,{p['boss'] for p in dun.places if p.get('boss')},log=ref)
    n,a,b=next(x for x in B if x[0]==sys.argv[1]); b=b or side.n
    o=Counter(); h=Counter()
    for x in taken:
        if a<=x.t<=b: o[x.spell]+=x.original; h[x.spell]+=1
    print(ref,n,f'{a:.0f}-{b:.0f} {b-a:.0f}s',{k:(f'{v/1e6:.1f}M',h[k]) for k,v in o.most_common(9)})
