"""Proof read of the cached log pages: does the creature that takes Lunar Beam's target damage 1270292 take the area damage 414613 in the same second?"""
import json,glob,gzip,collections,sys,os
code=sys.argv[1]; ev=set()
for f in glob.glob('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs/**/*',recursive=True):
    if not os.path.isfile(f): continue
    try: raw=gzip.open(f,'rt').read() if f.endswith('.gz') else open(f,errors='ignore').read()
    except Exception: continue
    if code not in raw and code not in f: continue
    if '414613' not in raw: continue
    def walk(o):
        if isinstance(o,dict):
            a=o.get('abilityGameID')
            if o.get('type')=='damage' and a in(414613,1270292): ev.add((o['timestamp'],a,o.get('targetID'),o.get('targetInstance',0),o.get('amount')))
            for v in o.values(): walk(v)
        elif isinstance(o,list):
            for v in o: walk(v)
    try: walk(json.loads(raw))
    except Exception as e: print('skip',f,e)
main=[e for e in ev if e[1]==1270292]; area=collections.defaultdict(list)
for e in ev:
    if e[1]==414613: area[(e[2],e[3])].append(e[0])
both=sum(any(abs(t-m[0])<=700 for t in area[(m[2],m[3])]) for m in main)
print(code,'target ticks',len(main),'with an area hit on the same creature within 0.7 s',both,'| area hits',sum(map(len,area.values())))
strikes=collections.defaultdict(set); last=None
for t,u in sorted((e[0],(e[2],e[3])) for e in ev if e[1]==414613):
    if last is None or t-last>120: last=t
    strikes[last].add(u)
print('creatures a strike',sorted(collections.Counter(len(v) for v in strikes.values()).items()))
hit=collections.Counter(); miss=collections.Counter()
for m in main:
    near=[(abs(s-m[0]),len(v),(m[2],m[3]) in v) for s,v in strikes.items() if abs(s-m[0])<=700]
    if not near: miss['no strike']+=1; continue
    _,n,h=min(near); (hit if h else miss)[n]+=1
print('strike holds the target',sorted(hit.items(),key=str),'| leaves it out',sorted(miss.items(),key=str))
