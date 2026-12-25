#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9", "psutil>=7.2,<8"]
# ///
"""One creature spell taken, by member and minute, ours beside each route's log: spelltaken.py ARCHIVE SPELL[,SPELL] FROM TO [--live]
Hits, damage before absorbs and what shields took, over the same seconds of the key's clock."""
import sys, importlib.machinery, importlib.util
from collections import Counter, defaultdict
L=importlib.machinery.SourceFileLoader('mprun','/home/accoleon/wowmidnight/tools/mplus-run/mplus-run'); m=importlib.util.module_from_spec(importlib.util.spec_from_loader('mprun',L)); sys.modules['mprun']=m; L.exec_module(m)
dun=m.Dungeon(m.DUNGEONS/'den-of-nalorakk.toml'); live='--live' in sys.argv; db=m.arc.Archive(sys.argv[1],None if live else m.mpc.runtime_root(),live)
spells={int(x) for x in sys.argv[2].split(',')}; a,b=float(sys.argv[3]),float(sys.argv[4]); logs={}
def fmt(h): return '; '.join(f"{s} {n} hits {l/1e3:.0f}k before absorbs, {ab/1e3:.0f}k absorbed" for s,(n,l,ab,mx) in sorted(h.items(),key=lambda x:-x[1][1]))
def tally(rows):
    h={}
    for s,l,ab in rows: x=h.setdefault(s,[0,0,0,0]); x[0]+=1; x[1]+=l; x[2]+=ab; x[3]=max(x[3],l+ab)
    return h
for key in db.keys(m.mpc.SPEC_NAMES,dun.mode):
    rows=db.read(key,b)
    print('ours',key.label,key.route,fmt(tally((key.members[x.guid]['spec'],x.original,x.absorbed) for x in rows.taken if x.spell in spells and a<=x.t<=b and x.guid in key.members)))
    logs[key.route]=dun.log_beside(key.route,key.level,[p['spec'] for p in key.members.values()])['log']
for route,ref in logs.items():
    r=m.mpc.resolve_ref(ref,m.mpc.WclCache(m.mpc.runtime_root()/'cache'/'warcraftlogs')); P=r.players(); d,taken,side=m.places.log_side(m.mpc,dun,r)
    print('log ',ref,route,fmt(tally((P[x.guid]['spec'],x.original,x.absorbed) for x in taken if x.spell in spells and a<=x.t<=b)))
