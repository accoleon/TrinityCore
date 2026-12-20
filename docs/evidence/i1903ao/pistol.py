import json,bisect,statistics as st,collections,sys,re
d=json.load(open('i1903q-ref-hoard.json'));c=json.load(open('i1903q-ref-casts.json'))
casts=sorted([e for e in c if e.get('sourceID')==5 and e.get('attackPower')],key=lambda e:e['timestamp'])
ts=[e['timestamp'] for e in casts]
ev=sorted([e for e in d['events'] if e['sourceID']==5 and e.get('abilityGameID')==185763 and e.get('type')=='damage'],key=lambda e:e['timestamp'])
groups=collections.defaultdict(list); prev=-10**9
for e in ev:
    first = e['timestamp']-prev>400; prev=e['timestamp']
    if e.get('hitType')!=1: continue
    cs=casts[bisect.bisect_right(ts,e['timestamp'])-1]; v=cs['versatility']/10000
    m=e['unmitigatedAmount']/(cs['attackPower']*0.834)/(1+v)
    b=e['buffs'].split('.')
    groups[('first' if first else 'extra','AR' if '13750' in b else '-','BtE' if '315341' in b else '-')].append(m)
ours=collections.defaultdict(list)
for l in open('ai-Server.log'):
    if 'spell 185763 eff' not in l: continue
    m=re.search(r'pctDone ([\d.]+) pre \d+ post \d+ spellmodMul ([\d.]+) mods\[(.*)\]',l)
    if not m: continue
    pd=float(m.group(1)); sm=float(m.group(2)); mods=m.group(3)
    extra=pd<1.1
    ours[('extra' if extra else 'first','AR' if '13750:' in mods else '-','BtE' if '315341:' in mods else '-')].append(sm*(0.8 if extra else 1.0))
print('group | ref n | ref AP x 0.834 x M (no Versatility) | ours n | ours spellmodMul (x0.8 for extra shots) | ours/ref')
for k in sorted(set(groups)|set(ours)):
    r=groups.get(k,[]); o=ours.get(k,[])
    rm=st.median(r) if r else None; om=st.median(o) if o else None
    print(k, len(r), rm and round(rm,3), len(o), om and round(om,3), (rm and om) and round(om/rm,3))
