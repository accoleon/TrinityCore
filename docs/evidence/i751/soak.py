import re, sys, collections
soak="Todd Goane Ceresam Hydro Tritus Jessie Cathal Denaian Broach Thaalides Nakaghul Murdoch Orddon Donwaz Amorllan Worg Deacon Aitruk Hakzarn Danash".split()
lines=open(sys.argv[1], errors='replace').read().splitlines()
B=collections.defaultdict(lambda: dict(start=0,arr=0,ab=0,stops=[],kinds=collections.Counter(),fails=[],open={},loop=0,failsteps=0,logins=0))
synth=0; old=0
startre=re.compile(r"Bot '(\w+)' trip (\d+) start")
for l in lines:
    if re.search(r'planner:|planner hop|by portal:|by transit:|by taxi:|hearths from map|router shadow', l): old+=1
    for m in re.finditer(r'edge[ _"id:]*?(\d{10,})', l):
        if int(m.group(1))>=2147483648: synth+=1
    m=re.search(r"Bot '(\w+)' ", l)
    if not m or m.group(1) not in soak: 
        m2=re.search(r"Logging in bot '(\w+)'", l)
        if m2 and m2.group(1) in soak: B[m2.group(1)]['logins']+=1
        continue
    b=m.group(1); d=B[b]; ts=l[:19]
    if (m:=re.search(r"trip (\d+) start site=(\w+) map (\d+) -> map (\d+) hops=(\d+)", l)):
        d['start']+=1; d['open'][m.group(1)]=(ts,m.group(2),m.group(3),m.group(4))
    elif (m:=re.search(r"trip (\d+) hop \d+/\d+ (\w+) edge (\d+) .* done", l)):
        d['kinds'][m.group(2)]+=1
    elif (m:=re.search(r"trip (\d+) arrived", l)):
        d['arr']+=1; d['open'].pop(m.group(1),None)
    elif (m:=re.search(r"trip (\d+) abandoned: (\w+)", l)):
        d['ab']+=1; d['open'].pop(m.group(1),None)
    elif (m:=re.search(r"trip (\d+) hop \d+/\d+ edge (\d+) failed: (.*) \[(\w+): (\w+)\]", l)):
        d['fails'].append((ts,m.group(1),m.group(2),m.group(4),m.group(5),m.group(3)[:90]))
    elif (m:=re.search(r"route stop: (\w+) \((.*)\)$", l)):
        d['stops'].append((ts,m.group(1),m.group(2)[:260]))
    if 'retrying' in l and 'after a relog' in l: d['loop']+=1
    if re.search(r"Bot '\w+' failed .* step \d+", l): d['failsteps']+=1
T=collections.Counter()
print("bot | starts | arrived | abandoned | open | route stops | hops by kind | step fails | relog-retries")
for b in soak:
    d=B[b]
    T['start']+=d['start']; T['arr']+=d['arr']; T['ab']+=d['ab']; T['open']+=len(d['open']); T['stops']+=len(d['stops'])
    for k,v in d['kinds'].items(): T['k'+k]+=v
    print(f"{b} | {d['start']} | {d['arr']} | {d['ab']} | {len(d['open'])} | {','.join(s[1] for s in d['stops']) or '-'} | {dict(d['kinds'])} | {d['failsteps']} | {d['loop']}")
print("TOTALS", dict(T), "synthetic_edge_ids", synth, "old_path", old)
print("\nOPEN trips:"); [print(b, t, v) for b in soak for t,v in B[b]['open'].items()]
print("\nFAILS:"); [print(b, *f) for b in soak for f in B[b]['fails']]
print("\nSTOPS:"); [print(b, *s) for b in soak for s in B[b]['stops']]
dup=[(b,f[1],f[2]) for b in soak for f in B[b]['fails']]
c=collections.Counter(dup); print("\nsame-edge-twice-in-trip:", [k for k,v in c.items() if v>1])
