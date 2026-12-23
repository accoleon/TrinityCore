import json,re,os,difflib
T='/home/accoleon/wowmidnight-runtime/stacks/active/i1378h/tree/docs/evidence/i1378c/video-casts.tsv'
kits=json.load(open('/tmp/i1378h-ocr/tools/kits.json'))
N=set(a for v in kits.values() for a in v if a!='Thorn')|{'Null-Magic Missiles','Super Shrink Ray','Beckon Dragonhawk','Flaming Trickshot','Explosive Scattershot','Shoot','Lava Burst','Chain Lightning','Earthgrab Totem','Gut-Wrenching Shock','Multi-Shrink Ray','Missile Barrage','Orbital Rupture','Umbral Barrage','Wretched Hunger','Unholy Rupture','Totemic Call','Root Awakening','Gift of the Bloom','Fireball Volley','Astral Impact','Mini Masher 9000','Burning Down','Fallback','Verdant Blade','Celestial Wrath','Bristle Burst','Mind Rot','Mass Mind Flay'}
C={re.sub('[^a-z]','',n.lower()):n for n in N}
def rec(s):
    c=re.sub('[^a-z]','',s.lower())
    if c in C: return C[c]
    if len(c)<7: return None
    m=difflib.get_close_matches(c,C,1,0.85)
    return C[m[0]] if m else None
seen=set()
for l in open(T).read().splitlines()[1:]:
    a=l.split('\t')
    if a[2]=='Normal' or a[1] in seen: continue
    seen.add(a[1])
    ev=[]
    for d in ('dense','late'):
        f=f'/tmp/i1378h-ocr/ocr/{d}/{a[1]}.jsonl'
        if not os.path.exists(f): continue
        for j in map(json.loads,open(f)):
            for x in j[1]:
                n=rec(str(x[2]))
                if n: ev.append((j[0],n))
    ev.sort(); g=[]; last={}
    for t,n in ev:
        i=last.get(n)
        if i is not None and t-g[i][1]<=1.6: g[i][1]=t
        else: g.append([t,t,n]); last[n]=len(g)-1
    if not g: continue
    # last window: gap >25s splits
    w=[[g[0]]]
    for x in g[1:]:
        if x[0]-w[-1][-1][0]>25: w.append([])
        w[-1].append(x)
    s=' '.join(f"{n}@{b-w[-1][0][0]:.1f}({e-b:.0f})" for b,e,n in w[-1])
    print(f"{a[0]} {a[2]} {a[1]} t0={w[-1][0][0]}: {s}")
