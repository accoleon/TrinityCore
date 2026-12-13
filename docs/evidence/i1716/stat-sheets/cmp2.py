# staged-vs-reference sheet with the bot's transient proc auras (a SpellMisc duration) taken out
import json,re,sys,subprocess,functools
stage,refj,stats,suffix=sys.argv[1:5]
W='/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2'
@functools.lru_cache(None)
def timed(s):
    o=subprocess.run([W,'find','SpellMisc','--where',f'SpellID={s}'],capture_output=True,text=True).stdout
    m=re.search(r'DurationIndex=(\d+)',o); return bool(m)
MASK={'Crit':(1<<8)|(1<<9)|(1<<10),'Haste':(1<<17)|(1<<18)|(1<<19),'Mastery':1<<25,'Versatility':(1<<28)|(1<<29)|(1<<30)}
ref=json.load(open(refj))['roster']
hdr=[]
for l in open(stage):
    m=re.match(r'#\s+(\w+)\s+(\w+)\s+(\w+)\s+(\d+)\s*$',l)
    if m: hdr.append(m.groups())
S={};cur=None;removed={}
for l in open(stats):
    m=re.match(r'(\S+) level \d+ spec \d+ ilvl ([\d.]+) \| str (\d+) agi (\d+) sta (\d+) int (\d+)',l)
    if m:
        cur=m.group(1); S[cur]=dict(ilvl=float(m.group(2)),Strength=int(m.group(3)),Agility=int(m.group(4)),Stamina=int(m.group(5)),Intellect=int(m.group(6))); removed[cur]=[]; continue
    m=re.search(r'rating crit (\d+) .*haste (\d+) .*mastery (\d+) .*vers (\d+)',l)
    if m and cur: S[cur].update(Crit=int(m.group(1)),Haste=int(m.group(2)),Mastery=int(m.group(3)),Versatility=int(m.group(4))); continue
    m=re.match(r"\s+aura (\d+) '(.*)' eff \d type (189|29) misc (-?\d+) amount (-?[\d.]+)",l)
    if m and cur and timed(int(m.group(1))):
        sid,name,typ,misc,amt=int(m.group(1)),m.group(2),int(m.group(3)),int(m.group(4)),float(m.group(5))
        amt=int(round(amt))
        if not amt: continue
        if typ==189:
            for k,mk in MASK.items():
                if misc & mk: S[cur][k]-=amt
        elif typ==29 and misc in (-2,-1):
            for k in ('Strength','Agility','Intellect'): S[cur][k]-=amt
        removed[cur].append(f"{name}({amt})")
used=set();bad=0;out=[]
print(f"{'bot':14}{'spec':24}{'ilvl':>11}  {'primary':>16} {'crit':>16} {'haste':>16} {'mastery':>16} {'vers':>16}   procs removed")
for name,cls,spec,il in hdr:
    sp=f"{cls}-{spec}"
    cands=[(abs(r['item_level']-int(il)),i) for i,r in enumerate(ref) if r['spec']==sp and i not in used]
    _,i=min(cands); used.add(i); r=ref[i]; b=S[name+suffix]
    def c(k,rv):
        bv=b[k]; q=bv/rv if rv else float('inf') if bv else 1.0; f='*' if not 0.95<=q<=1.05 else ' '
        return f"{bv}/{rv} {q:.2f}{f}"
    cols=[c(r['primary'],r['primary_value'])]+[c(k,r['stats'][k]) for k in ('Crit','Haste','Mastery','Versatility')]
    if any(x.endswith('*') for x in cols): bad+=1
    print(f"{name+suffix:14}{sp:24}{b['ilvl']:>6}/{r['item_level']:<4} "+" ".join(f"{x:>16}" for x in cols)+"   "+",".join(removed[name+suffix]))
print('bots with primary or a secondary outside 0.95-1.05:',bad,'of',len(hdr))
