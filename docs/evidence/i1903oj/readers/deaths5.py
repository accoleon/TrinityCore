#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9", "psutil>=7.2,<8"]
# ///
"""Every death with the health lost in the last 5 s by source, then the deaths by place and by cause: deaths5.py ARCHIVE OUT.json
Places, rows and routes are those of tools/mplus-run (its own modules). A death within 30 s after another of its key belongs to that group."""
import re, subprocess, sys, json, importlib.machinery, importlib.util
from collections import Counter, defaultdict
L=importlib.machinery.SourceFileLoader('mprun','/home/accoleon/wowmidnight/tools/mplus-run/mplus-run'); m=importlib.util.module_from_spec(importlib.util.spec_from_loader('mprun',L)); sys.modules['mprun']=m; L.exec_module(m)
from pathlib import Path
dun=m.Dungeon(m.DUNGEONS/'den-of-nalorakk.toml'); db=m.arc.Archive(sys.argv[1],m.mpc.runtime_root()) if '--live' not in sys.argv else None
if '--live' in sys.argv: db=m.arc.Archive(sys.argv[1],None,True)
path,run=m.arc.split_spec(sys.argv[1])
names=db.con.execute  # spell names from DB2
SP={r.get('ID'):r.get('Name') or r.get('Name_lang') for r in m.db2('SpellName')}
def spell_name(i):
    if not SP.get(i):
        out=subprocess.run(['/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2','get','SpellName','--id',str(i)],capture_output=True,text=True).stdout; f=re.search(r'^Name\s+(.+?)\s*$',out,re.M); SP[i]=f[1] if f else '?'
    return SP[i]
allk=[]
import inspect
for key in db.keys(m.mpc.SPEC_NAMES, dun.mode):
    if run and key.run!=run: continue
    rows=db.read(key,2000); side=m.Side(dun,rows.damage,[x for x in rows.taken if x.entry],rows.end)
    bounds=m.places.key_bounds(dun,rows,side); st=[]; reach=0
    for i,(n,a,_) in enumerate(bounds):  # a creature of a later place can join an earlier fight: a place starts once every earlier one has
        if a is not None: reach=max(reach,a); st.append((reach,i,n))
    at=lambda t: next((n for a,_,n in reversed(st) if a<=t),'start')
    out=[]; last=-99
    for t,g in rows.died:
        mem=key.members[g]; own=[x for x in rows.taken if x.guid==g and t-5<=x.t<=t+.3]
        kill=next((x for x in reversed(own) if x.killed),own[-1] if own else None); lost=Counter()
        lab=lambda x:(x.name or '?')+': '+(spell_name(x.spell)+f' {x.spell}' if x.spell else 'melee')
        for x in own: lost[lab(x)]+=x.lost
        full=max((x.max_hp for x in own),default=1); prev=[u for u,_ in rows.died if 0<t-u<30]
        dead=[key.members[h]['spec'] for u,h in rows.died if u<t and not any(r[1]==h and u<r[0]<=t for r in rows.revived)]
        out.append(dict(key=key.label,route=key.route,t=round(t,1),place=at(t),spec=mem['spec'],role=mem['role'],starts=not prev,kill=lab(kill) if kill else '?',max_hp=full,
            lost=[(k,round(v/1000),round(100*v/full)) for k,v in lost.most_common(5)],alive=len(side.alive[min(int(t),side.n-1)]),dead=sorted(set(dead)),tank_yd=db.apart(key,t,g,key.role('tank'))))
    allk.append(dict(key=key.label,route=key.route,end=rows.end,complete=rows.complete,wipes=rows.wipes,deaths=out,bounds=bounds))
json.dump(allk,open(sys.argv[2],'w'),default=str)
for k in allk:
    c=k['complete']; print(f"\n{k['key']} {k['route']}: read to {k['end']:.0f} s, "+(f"finished {c['elapsed_s']:.0f} s in_time={c['in_time']}" if c else 'not finished')+f", {len(k['deaths'])} deaths, wipes {[round(w) for w in k['wipes']]}")
    for d in k['deaths']:
        print(f"  {'*' if d['starts'] else ' '} {d['t']:7.1f} {d['place']:20s} {d['spec']:22s} {d['kill']} | "+'; '.join(f'{a} {b}k ({p}%)' for a,b,p in d['lost'])+f" | creatures {d['alive']}"+(f", {d['tank_yd']:.0f} yd from the tank" if d['tank_yd'] else '')+(f", dead: {', '.join(d['dead'])}" if d['dead'] else ''))
D=[d for k in allk for d in k['deaths']]
print('\nby place: deaths / that start a group / keys'); 
for p,n in Counter(d['place'] for d in D).most_common(): x=[d for d in D if d['place']==p]; print(f"  {p:22s} {n:3d} {sum(d['starts'] for d in x):3d} {len({d['key'] for d in x}):3d}  roles {dict(Counter(d['role'] for d in x))}")
for title,f in (('killing blow, all deaths',lambda d:1),('killing blow, deaths that start a group',lambda d:d['starts'])):
    print('\nby '+title)
    for p,n in Counter(d['kill'] for d in D if f(d)).most_common(25): print(f'  {n:3d} {p}  '+str(dict(Counter(d['place'] for d in D if f(d) and d['kill']==p))))
print('\nby specialization',Counter(d['spec'] for d in D).most_common())
