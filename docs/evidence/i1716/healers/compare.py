#!/usr/bin/env python3
"""Per spec, ours over the reference player (healing for healers, damage otherwise), summed over the spec's bots:
this run's copies x and y (healers/) against remeasure2's d-p and d-q (same reference YrXcwT3CxzbGtPQg#1). Run from docs/evidence/i1716."""
import re, statistics
HEAL={'Druid-Restoration','Monk-Mistweaver','Paladin-Holy','Priest-Discipline','Priest-Holy','Shaman-Restoration','Evoker-Preservation'}
def ratios(path):
    txt=open(path).read()
    sec=txt.split('Each bot against its own reference player')[1]
    acc={}
    for m in re.finditer(r'^(\w+)\s+(\S+)\s+against .+?\n(.*?)(?=^\w+\s+\S+\s+against |\Z)',sec,re.S|re.M):
        spec,body=m.group(2),m.group(3)
        a=re.search(r'damage ([\d.]+) / ([\d.]+) k/s\s+healing ([\d.]+) / ([\d.]+) k/s',body)
        if not a: continue
        o,r=(float(a.group(3)),float(a.group(4))) if spec in HEAL else (float(a.group(1)),float(a.group(2)))
        s=acc.setdefault(spec,[0,0]); s[0]+=o; s[1]+=r
    return {k:(v[0]/v[1] if v[1] else None) for k,v in acc.items()}
def kill(path):
    return re.search(r'kill, [\d:]+ \(([\d.]+) s\)',open(path).read()).group(1)
cols=[('d-p','remeasure2/d-p-ref-players.txt'),('d-q','remeasure2/d-q-ref-players.txt'),('x','healers/x-ref-players.txt'),('y','healers/y-ref-players.txt')]
R={c:ratios(p) for c,p in cols}
print('kill s: '+', '.join(f'{c} {kill(p)}' for c,p in cols)+'  (reference 156.1, band 156.1-195.2)')
print(f'{"spec":22}'+''.join(f'{c:>8}' for c,_ in cols)+f'{"before":>9}{"after":>8}  flag')
for s in sorted(set().union(*R.values())):
    v=[R[c].get(s) for c,_ in cols]
    b=[x for x in v[:2] if x is not None]; a=[x for x in v[2:] if x is not None]
    bm=statistics.median(b) if b else None; am=statistics.median(a) if a else None
    def inb(x): return x is not None and 0.8<=x<=1.25
    flag='' if am is None or bm is None else ('worse' if (inb(bm) and not inb(am)) or (not inb(am) and abs(am-1)>abs(bm-1)+0.05) else '')
    print(f'{s:22}'+''.join(f'{x:8.2f}' if x is not None else f'{"":>8}' for x in v)+(f'{bm:9.2f}' if bm else f'{"":>9}')+(f'{am:8.2f}' if am else f'{"":>8}')+'  '+flag)
