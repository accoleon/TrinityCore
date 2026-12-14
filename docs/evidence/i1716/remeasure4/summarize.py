#!/usr/bin/env python3
"""Builds summary.txt from the telemetry outputs in this directory (run from here)."""
import re, statistics
from collections import defaultdict
COPIES=[('c-x','Qd8 x',1),('c-y','Qd8 y',2),('d-p','default p',3),('d-q','default q',5)]
HEAL={'Druid-Restoration','Monk-Mistweaver','Paladin-Holy','Priest-Discipline','Priest-Holy','Shaman-Restoration','Evoker-Preservation'}
def rows(txt,start,cols):
    out=[];sec=False
    for ln in txt.split('\n'):
        if ln.startswith(start): sec=True;continue
        if sec:
            if not ln.strip(): break
            out.append(ln)
    return out
data={}   # copy -> bot -> dict
meta={}
for lab,name,enc in COPIES:
    ref=open(f'{lab}-ref-players.txt').read()
    wcl=open(f'{lab}-wcl.txt').read()
    kt=re.search(r'kill time ([\d.]+) s against the reference ([\d.]+) s, band ([\d.]+) - ([\d.]+) s.*?: (in band|[^\n]*)',ref)
    meta[lab]=kt.groups()
    bots={}
    sec=ref.split('Each bot against its own reference player')[1]
    for m in re.finditer(r'^(\w+)\s+(\S+)\s+against (.+?)\s+\(item level ([\d.]+) / ([\d.]+)\)\n(.*?)(?=^\w+\s+\S+\s+against |\Z)',sec,re.S|re.M):
        n,spec,rl,il,ril,body=m.groups()
        a=re.search(r'damage ([\d.]+) / ([\d.]+) k/s\s+healing ([\d.]+) / ([\d.]+) k/s',body)
        ab=[]
        for l in body.split('\n'):
            mm=re.match(r'^(.+?)\s{2,}(damage|healing)\s+(\d+)\s+(\d+)\s+(\d*)\s+(\d*)\s',l)
            if mm and mm.group(2)=='damage':
                nm,k,c,rc,pc,rpc=mm.groups()[0],mm.group(2),int(mm.group(3)),int(mm.group(4)),mm.group(5),mm.group(6)
                if (c and pc) or (rc and rpc): ab.append((nm,c,rc,int(pc or 0),int(rpc or 0)))
        bots[n]=dict(spec=spec,ref=rl,dmg=float(a.group(1)),rdmg=float(a.group(2)),heal=float(a.group(3)),rheal=float(a.group(4)),ab=ab)
    # spec median vs_ref from wcl
    for ln in rows(wcl,'Damage done',0)[1:]:
        p=ln.split()
        if len(p)>=14 and p[0] in bots: bots[p[0]]['dmed']=float(p[11]);bots[p[0]]['dvs']=float(p[12])
    for ln in rows(wcl,'Healing done',0)[1:]:
        p=ln.split()
        if p and p[0] in bots:
            try: bots[p[0]]['hmed']=float(p[-5]);bots[p[0]]['hvs']=float(p[-4])
            except Exception: pass
    data[lab]=bots
specs=sorted({b['spec'] for d in data.values() for b in d.values()})
def fl(x): return '' if x is None else f'{x:.2f}'+(' *' if (x<0.8 or x>1.25) else '')
out=[]
out.append('Item 1716 remeasure 4: four concurrent raid finder Nek\'zali raids, one build (bots 97425aba60), pre-pull flasks staged')
out.append('copies: c-x = Qd8PDF6ZC7MtLWXG#22 suffix cx (encounter 1), c-y = same suffix cy (encounter 2), d-p = YrXcwT3CxzbGtPQg#1 suffix p (encounter 3), d-q = same suffix q re-pulled as a fresh copy suffix r (encounter 5; the first pull, encounter 4 at 145.1 s, and the re-pull at 146.5 s were both faster than the reference band, d-q-outofband-enc4-* is the first pull)')
out.append('')
out.append('Kill time against the reference band')
for lab,name,enc in COPIES:
    k=meta[lab]; out.append(f'  {lab} ({name}): {k[0]} s, reference {k[1]} s, band {k[2]} - {k[3]} s: {k[4]}')
out.append('')
out.append('Per spec. Ratio = ours / reference, summed over the spec\'s bots in the copy. "ref" = against the bot\'s own reference player, "med" = against the Warcraft Logs raid finder spec median (10 kills). Damage k/s for damage and tank specs, healing k/s for healer specs. * = outside 0.80-1.25')
hdr=f'{"spec":22}{"n(copies)":>8} {"measure":7}'+''.join(f'{lab+" ref":>11}{lab+" med":>11}' for lab,_,_ in COPIES)+f'{"ref median":>12}{"med median":>12}'
out.append(hdr)
gaps=[]
flagspec={}
for sp in specs:
    heal=sp in HEAL
    cells=[];rs=[];ms=[];ns=[]
    for lab,_,_ in COPIES:
        bs=[b for b in data[lab].values() if b['spec']==sp]
        ns.append(str(len(bs)))
        if not bs: cells+=['','']; continue
        if heal:
            o=sum(b['heal'] for b in bs); r=sum(b['rheal'] for b in bs)
            med=[b['hvs'] for b in bs if 'hvs' in b]
        else:
            o=sum(b['dmg'] for b in bs); r=sum(b['rdmg'] for b in bs)
            med=[b['dvs'] for b in bs if 'dvs' in b]
            gaps.append((sp,lab,r-o,bs))
        rr=o/r if r else None; mm=sum(med)/len(med) if med else None
        rs.append(rr) if rr is not None else 0; ms.append(mm) if mm is not None else 0
        cells+=[fl(rr),fl(mm)]
    med1=statistics.median(rs) if rs else None; med2=statistics.median(ms) if ms else None
    flagspec[sp]=(med1,med2)
    out.append(f'{sp:22}{'/'.join(ns):>8} {"heal" if heal else "damage":7}'+''.join(f'{c:>11}' for c in cells)+f'{fl(med1):>12}{fl(med2):>12}')

out.append('')
out.append('Specs outside 0.80-1.25 on either measure (median over the four copies): ref / med')
for sp,(a,b) in flagspec.items():
    if (a is not None and not .8<=a<=1.25) or (b is not None and not .8<=b<=1.25):
        out.append(f'  {sp}: {fl(a)} / {fl(b)}')
out.append('')
# remeasure 3 beside remeasure 4 (medians over the four copies)
r3={}
for ln in open('/tmp/r3summary.txt') if False else open('remeasure3-summary.txt'):
    if ln.startswith('spec '): inrow=True; continue
    m=re.match(r'^(\S+-\S+)\s+(\d\S*)\s+(damage|heal)\s+(.*)$',ln)
    if m:
        vals=re.findall(r'(\d+\.\d+)',m.group(4))
        if len(vals)>=2: r3[m.group(1)]=(float(vals[-2]),float(vals[-1]))
out.append('Median over the copies, remeasure 4 beside remeasure 3 (bots bad55cf5f9): ratio to own reference player, ratio to raid finder spec median')
out.append(f'{"spec":22}{"r4 ref":>9}{"r3 ref":>9}{"r4 med":>9}{"r3 med":>9}')
for sp,(a,b) in flagspec.items():
    o=r3.get(sp)
    out.append(f'{sp:22}{fl(a):>9}{(fl(o[0]) if o else "-"):>9}{fl(b):>9}{(fl(o[1]) if o else "-"):>9}')
out.append('')
# largest damage gaps against the reference player: summed k/s missing per spec over the four copies
tot=defaultdict(float); bsp=defaultdict(list)
for sp,lab,g,bs in gaps:
    tot[sp]+=g
    for b in bs: bsp[sp].append((lab,b))
out.append('Damage gap against the reference player, k/s summed over the spec\'s bots in the four copies (reference minus ours)')
top=sorted(tot,key=lambda k:-tot[k])
r3g={}
for ln in open('remeasure3-summary.txt'):
    m=re.match(r'^  (\S+-\S+)\s+(-?[\d.]+) k/s',ln)
    if m: r3g[m.group(1)]=float(m.group(2))
out.append(f'  {"spec":22}{"r4 k/s":>9}{"r3 k/s":>9}')
for sp in top: out.append(f'  {sp:22}{tot[sp]:9.1f}{r3g.get(sp,float("nan")):9.1f}')
out.append('')
low=[sp for sp in top if flagspec[sp][0] is not None and not .8<=flagspec[sp][0]<=1.25]
out.append('Specs outside 0.80-1.25 of their own reference player (damage specs): '+', '.join(low))
out.append('')
for sp in low:
    nb=len(bsp[sp])
    out.append(f'Top abilities by missing damage: {sp} ({nb} bot-copies; ability rows are each bot\'s top 10 by share, damage kind with casts counted; casts, per cast, total summed/averaged over the bot-copies; missing = reference total - ours)')
    agg=defaultdict(lambda:[0,0,0,0,0.0,0.0])
    for lab,b in bsp[sp]:
        for nm,c,rc,pc,rpc in b['ab']:
            a=agg[nm]; a[0]+=c;a[1]+=rc;a[2]+=pc*c;a[3]+=rpc*rc;a[4]+=c*pc;a[5]+=rc*rpc
    lst=sorted(agg.items(),key=lambda kv:-(kv[1][5]-kv[1][4]))[:3]
    out.append(f'  {"ability":24}{"casts":>7}{"ref_casts":>10}{"per_cast":>10}{"ref_per_cast":>13}{"total":>13}{"ref_total":>13}{"missing":>13}')
    for nm,a in lst:
        pc=a[4]/a[0] if a[0] else 0; rpc=a[5]/a[1] if a[1] else 0
        out.append(f'  {nm:24}{a[0]:>7}{a[1]:>10}{pc:>10.0f}{rpc:>13.0f}{a[4]:>13.0f}{a[5]:>13.0f}{a[5]-a[4]:>13.0f}')
    out.append('')
open('summary.txt','w').write('\n'.join(out)+'\n')
print('\n'.join(out))
