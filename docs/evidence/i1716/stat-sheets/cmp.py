import json,re,sys
stage,refj,stats=sys.argv[1:4]
ref=json.load(open(refj))['roster']
hdr=[]
for l in open(stage):
    m=re.match(r'#\s+(\w+)\s+(\w+)\s+(\w+)\s+(\d+)\s*$',l)
    if m: hdr.append(m.groups())
suffix=sys.argv[4] if len(sys.argv)>4 else 'c'
S={}
cur=None
for l in open(stats):
    m=re.match(r'(\S+) level \d+ spec \d+ ilvl ([\d.]+) \| str (\d+) agi (\d+) sta (\d+) int (\d+)',l)
    if m:
        cur=m.group(1); S[cur]=dict(ilvl=float(m.group(2)),Strength=int(m.group(3)),Agility=int(m.group(4)),Stamina=int(m.group(5)),Intellect=int(m.group(6)))
        continue
    m=re.search(r'crit (\d+) .*haste (\d+) .*mastery (\d+) .*vers (\d+)',l)
    if m and cur: S[cur].update(Crit=int(m.group(1)),Haste=int(m.group(2)),Mastery=int(m.group(3)),Versatility=int(m.group(4)))
used=set()
print(f"{'bot':14}{'spec':24}{'ilvl':>11}  {'primary':>16} {'crit':>14} {'haste':>14} {'mastery':>14} {'vers':>14} {'stamina':>18}")
bad=0
for name,cls,spec,il in hdr:
    sp=f"{cls}-{spec}"
    cands=[(abs(r['item_level']-int(il)),i) for i,r in enumerate(ref) if r['spec']==sp and i not in used]
    if not cands: print(name,'no ref');continue
    _,i=min(cands); used.add(i); r=ref[i]
    b=S.get(name+suffix)
    if not b: print(name,'no stats');continue
    def c(k,rv):
        bv=b[k]; q=bv/rv if rv else 0; f='*' if not 0.95<=q<=1.05 else ' '
        return f"{bv}/{rv} {q:.2f}{f}"
    cols=[c(r['primary'],r['primary_value'])]+[c(k,r['stats'][k]) for k in ('Crit','Haste','Mastery','Versatility','Stamina')]
    if any(x.endswith('*') for x in cols[:5]): bad+=1
    print(f"{name+suffix:14}{sp:24}{b['ilvl']:>6}/{r['item_level']:<4} "+" ".join(f"{x:>16}" for x in cols))
print('bots with primary/secondary outside 0.95-1.05:',bad)
