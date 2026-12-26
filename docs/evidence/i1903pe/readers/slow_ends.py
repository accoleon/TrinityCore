#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9", "psutil>=7.2,<8"]
# ///
"""Which casts end a slow in the stored logs: every enemy or friendly spell with a slow effect (SpellEffect aura 33) standing on a player when a member
casts, and whether it falls within 0.15 s after the cast and before its own end. slow_ends.py SLOWS.json (spell -> list of (mechanic, amount))."""
import sys, importlib.machinery, importlib.util, collections, re, glob, os, json, bisect
L=importlib.machinery.SourceFileLoader('mprun','/home/accoleon/wowmidnight/tools/mplus-run/mplus-run'); m=importlib.util.module_from_spec(importlib.util.spec_from_loader('mprun',L)); sys.modules['mprun']=m; L.exec_module(m)
W=m.mpc.WclCache(m.mpc.runtime_root()/'cache'/'warcraftlogs')
S={int(k):v for k,v in json.load(open(sys.argv[1])).items()}
runs=sorted(os.path.basename(p)[:-5] for p in glob.glob('/home/accoleon/wowmidnight/docs/reference/mplus/*/*.json'))
T=collections.defaultdict(lambda:collections.Counter()); names={}; dur=collections.defaultdict(list); hold=[]; nlog=0
for ref in runs:
    try: r=m.mpc.resolve_ref(ref,W); P=r.players(); act,ab=r.master()
    except BaseException as e: continue
    names.update(ab)
    ev=lambda d,h='Friendlies': r.events(d,h,extra_ok=True,check=False)
    db=[e for e in ev('Debuffs') if e.get('targetID') in P and e.get('abilityGameID') in S]
    if not db: continue
    nlog+=1
    cs=[(e['timestamp'],e['sourceID'],e.get('targetID'),e['abilityGameID']) for e in ev('Casts') if e['type']=='cast' and e.get('sourceID') in P]
    up={}; spans=[]
    for e in db:
        k=(e['targetID'],e['abilityGameID'],e.get('sourceID'),e.get('sourceInstance'))
        if e['type'] in('applydebuff','refreshdebuff'): up.setdefault(k,e['timestamp'])
        elif e['type']=='removedebuff' and k in up:
            spans.append((k[0],k[1],up.pop(k),e['timestamp']))
    for who,s,a,b in spans: dur[s].append((b-a)/1000); hold.append((ref,who,s,a,b,cs,P[who]['spec']))
full={s:max(v) for s,v in dur.items()}
for ref,who,s,a,b,cs,sp in hold:
    early=(b-a)/1000<full[s]-0.4
    for t,src,tgt,spell in cs:
        if t<a+50 or t>b+20 or not (src==who or tgt==who): continue
        x=T[(spell,'self' if src==who else 'by another')]
        x['cast']+=1
        if early and b-t<=150: x['ended']+=1; x[('s',s)]+=1
print('logs with slows',nlog,'slows',{(s,names.get(s)):(len(v),round(full[s],1),S[s]) for s,v in dur.items()})
print('spell, casts under a slow, slows that fell with it before their end, which')
for k,x in sorted(T.items(),key=lambda q:-q[1]['ended']):
    if x['ended']: print(k[0],names.get(k[0]),k[1],'cast',x['cast'],'ended',x['ended'],{names.get(q[1]):n for q,n in x.items() if isinstance(q,tuple)})
