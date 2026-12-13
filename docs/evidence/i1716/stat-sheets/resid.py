import json,re,sys
stage,refj,items,suffix=sys.argv[1:5]
ref=json.load(open(refj))['roster']
hdr=[]
gear={}
cur=None
for l in open(stage):
    m=re.match(r'#\s+(\w+)\s+(\w+)\s+(\w+)\s+(\d+)\s*$',l)
    if m: hdr.append(m.groups())
    m=re.match(r'bot (\S+)',l)
    if m: cur=m.group(1); gear[cur]=[]
    m=re.match(r'\s+(\w+)=,id=(\d+)(.*)',l)
    if m and cur: gear[cur].append((m.group(1),m.group(2),m.group(3)))
S={};cur=None;IT={}
for l in open(items):
    m=re.match(r'(\S+) level 90 .*\| str (\d+) agi (\d+) sta (\d+) int (\d+)',l)
    if m: cur=m.group(1); S[cur]={};IT[cur]=[]; continue
    m=re.search(r'rating crit (\d+) .*haste (\d+) .*mastery (\d+) .*vers (\d+)',l)
    if m and cur: S[cur].update(Crit=int(m.group(1)),Haste=int(m.group(2)),Mastery=int(m.group(3)),Versatility=int(m.group(4)))
    m=re.match(r'\s+item slot (\d+) (\d+) ilvl (\d+).*\|(.*)',l)
    if m and cur: IT[cur].append(l.strip())
used=set()
K=('Crit','Haste','Mastery','Versatility')
for name,cls,spec,il in hdr:
    sp=f"{cls}-{spec}"
    cands=[(abs(r['item_level']-int(il)),i) for i,r in enumerate(ref) if r['spec']==sp and i not in used]
    _,i=min(cands); used.add(i); r=ref[i]; b=S[name+suffix]
    d={k:r['stats'][k]-b[k] for k in K}
    tb=sum(b[k] for k in K); tr=sum(r['stats'][k] for k in K)
    print(f"{name+suffix:14} total bot {tb} ref {tr} ({tr-tb:+d}) | ref-bot "+" ".join(f"{k[:4]} {d[k]:+d}" for k in K))
    if len(sys.argv)>5 and name+suffix in sys.argv[5].split(','):
        for g in gear[name+suffix]: print('    stage',g)
        for x in IT[name+suffix]: print('    ',x)
