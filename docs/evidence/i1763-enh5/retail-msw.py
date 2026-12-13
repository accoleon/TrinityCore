#!/usr/bin/env python3
"""Retail Maelstrom Weapon 344179 gains/spends of the Enhancement player (actor 5) of YrXcwT3CxzbGtPQg#1 from the
Warcraft Logs event pages wcl-ref cached (ability 344179; the player's casts and damage of its rotation spells), each
gain attributed to the player's events at the same millisecond."""
import json,gzip,collections,sys
msw=json.load(open('/tmp/msw-raw.json'))['data']['reportData']['report']['events']['data']
ab=json.load(gzip.open('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs/52d381c8b955da13cffe3f6bba7f691044c55833.json.gz'))['data']['reportData']['report']['events']['data']
ab=[e for e in ab if e.get('sourceID')==5 or e.get('type') in ('cast',) and e.get('sourceID')==5]
dur=156.1
stack=0; gains=[]; spends=[]; wasted=[]
prev_ts=None
for e in msw:
    t=e['type']
    if t=='applybuff': stack=1; gains.append(e['timestamp'])
    elif t=='applybuffstack': stack=e['stack']; gains.append(e['timestamp'])
    elif t=='removebuff': spends.append((e['timestamp'],stack)); stack=0
    elif t=='refreshbuff':
        # refresh without a stack event at the same timestamp: a gain at the cap
        if not any(g==e['timestamp'] for g in gains[-3:]) : wasted.append(e['timestamp'])
print(f"gains {len(gains)} ({len(gains)/dur*60:.1f}/min), refresh-without-stack (at cap) {len(wasted)} ({len(wasted)/dur*60:.1f}/min)")
print(f"spends {len(spends)} ({len(spends)/dur*60:.1f}/min), mean stacks spent {sum(s for _,s in spends)/len(spends):.2f}, hist {sorted(collections.Counter(s for _,s in spends).items())}")
# attribute each gain to the player's events at the same ms
byts=collections.defaultdict(list)
for e in ab: byts[e['timestamp']].append((e['type'],e['abilityGameID']))
src=collections.Counter()
for g in gains+wasted:
    evs=byts.get(g,[])
    key=';'.join(sorted(set(f"{t}:{a}" for t,a in evs))) or 'none'
    src[key]+=1
for k,v in src.most_common(25): print(f"{v:4d} {v/dur*60:5.1f}/min  {k}")
# spender at each removebuff
sp=collections.Counter()
for ts,s in spends:
    evs=[a for t,a in byts.get(ts,[]) if t=='cast']
    sp[str(evs)]+=1
print('spenders', sp.most_common())
