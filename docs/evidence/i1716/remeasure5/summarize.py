#!/usr/bin/env python3
"""Builds summary.txt for remeasure 5 from the telemetry outputs in this directory (run from here).
Reads remeasure4/ (sibling directory) for the remeasure 4 numbers, computed the same way.
Damage specs: ratio = summed dps ours / summed dps of the reference. Healer specs: ratio of raid healing share,
(bot hps / raid hps) / (reference player hps / reference raid hps)."""
import re, statistics, sys, os
from collections import defaultdict
HEAL={'Druid-Restoration','Monk-Mistweaver','Paladin-Holy','Priest-Discipline','Priest-Holy','Shaman-Restoration','Evoker-Preservation'}
ARMS='Warrior-Arms'
LABS=['c-x','c-y','d-p','d-q']
def num(t):
    try: float(t); return True
    except ValueError: return False
def load(d):
    data={};meta={}
    for lab in LABS:
        ref=open(f'{d}/{lab}-ref-players.txt').read()
        wcl=open(f'{d}/{lab}-wcl.txt').read()
        meta[lab]=re.search(r'kill time ([\d.]+) s against the reference ([\d.]+) s, band ([\d.]+) - ([\d.]+) s.*?: ([^\n]*)',ref).groups()
        enc=re.match(r'encounter (\d+):',ref).group(1)
        hp=re.search(r'^HPS\s+([\d.]+)\s+([\d.]+)',ref,re.M); raid=(float(hp.group(1)),float(hp.group(2)))
        bots={}
        sec=ref.split('Each bot against its own reference player')[1]
        for m in re.finditer(r'^(\w+)\s+(\S+)\s+against (.+?)\s+\(item level ([\d.]+) / ([\d.]+)\)\n(.*?)(?=^\w+\s+\S+\s+against |\Z)',sec,re.S|re.M):
            n,spec,rl,il,ril,body=m.groups()
            a=re.search(r'damage ([\d.]+) / ([\d.]+) k/s\s+healing ([\d.]+) / ([\d.]+) k/s',body)
            ab=[]
            for l in body.split('\n'):
                mm=re.match(r'^(.+?)\s{2,}(damage|healing)\s+(.*)$',l)
                if not mm: continue
                toks=mm.group(3).split(); ns=[]
                for t in toks:
                    if num(t): ns.append(float(t))
                    else: break
                if len(ns)>=4: ab.append((mm.group(1),mm.group(2),ns[-4],ns[-3]))
            bots[n]=dict(spec=spec,dmg=float(a.group(1)),rdmg=float(a.group(2)),heal=float(a.group(3)),rheal=float(a.group(4)),ab=ab)
        for ln in wcl.split('Damage done')[1].split('Healing done')[0].split('\n')[2:]:
            p=ln.split()
            if len(p)>=13 and p[0] in bots: bots[p[0]]['dmed']=float(p[11]);bots[p[0]]['dvs']=float(p[12])
        for ln in wcl.split('Healing done')[1].split('Damage taken')[0].split('\n')[2:]:
            p=ln.split()
            if p and p[0] in bots and len(p)>=13:
                bots[p[0]]['hmed']=float(p[-5]);bots[p[0]]['hvs']=float(p[-4]);bots[p[0]]['mshare']=float(p[-3])/100
        for b in bots.values():
            b['share']=b['heal']/raid[0]; b['rshare']=b['rheal']/raid[1]
        data[lab]=dict(bots=bots,raid=raid,enc=enc)
    return data,meta
def per_spec(data):
    """spec -> {lab: dict(ref, med, tot, n, o, r)}"""
    out=defaultdict(dict)
    for lab,d in data.items():
        by=defaultdict(list)
        for b in d['bots'].values(): by[b['spec']].append(b)
        for sp,bs in by.items():
            if sp in HEAL:
                s=sum(b['share'] for b in bs); rs=sum(b['rshare'] for b in bs)
                ms=[b['mshare'] for b in bs if 'mshare' in b]
                med=s/sum(ms) if ms and sum(ms)>0 else None
                o=sum(b['heal'] for b in bs); r=sum(b['rheal'] for b in bs)
                out[sp][lab]=dict(ref=s/rs if rs else None,med=med,tot=o/r if r else None,n=len(bs),o=o,r=r,gap=(rs*d['raid'][0]-o))
            else:
                o=sum(b['dmg'] for b in bs); r=sum(b['rdmg'] for b in bs)
                dm=[b for b in bs if 'dmed' in b]; mo=sum(b['dmg'] for b in dm); mr=sum(b['dmed'] for b in dm)/1000
                med=mo/mr if mr else None
                out[sp][lab]=dict(ref=o/r if r else None,med=med,tot=None,n=len(bs),o=o,r=r,gap=(r-o),mgap=(mr-mo) if mr else None)
    return out
def mid(xs):
    xs=[x for x in xs if x is not None]
    return statistics.median(xs) if xs else None
def fl(x): return '' if x is None else f'{x:.2f}'+(' *' if (x<0.8 or x>1.25) else '')
def inb(x): return x is not None and 0.8<=x<=1.25
def verdict(sp,ref,med):
    if sp==ARMS: return ('pass' if inb(med) else 'FAIL','judged on the raid finder spec median')
    if inb(ref): return ('pass','within band of its reference player')
    if ref is not None and ref>1.25 and inb(med): return ('pass','above 1.25 of the reference, within band of the spec median')
    return ('FAIL','outside the band')
d5,m5=load('.'); d4,m4=load(sys.argv[1] if len(sys.argv)>1 else '../remeasure4')
s5=per_spec(d5); s4=per_spec(d4)
out=[]
out.append("Item 1716 remeasure 5: four concurrent raid finder Nek'zali raids from remeasure5.stage (remeasure4.stage with the Arms bot of each roster staged from the raid finder median Arms player), slice i1716m6b, bots 5dda60c47f")
out.append('')
out.append('Kill time against the reference band (final pull of each copy; remeasure 4 beside)')
for lab in LABS:
    k=m5[lab]; k4=m4[lab]
    out.append(f'  {lab}: enc {d5[lab]["enc"]}: {k[0]} s, band {k[2]} - {k[3]} s: {k[4][:20]}   | remeasure 4: {k4[0]} s, band {k4[2]} - {k4[3]} s: {k4[4][:20]}')
out.append('')
out.append('Per spec. ref = ours / own reference player (healers: raid healing share ratio), med = ours / raid finder spec median (healers: share ratio), per copy; * = outside 0.80-1.25. "r4" = remeasure 4 median over the copies computed the same way. tot = total healing ours / reference player (diagnostic, healers).')
hdr=f'{"spec":22}{"n":>3} '+''.join(f'{lab+" ref":>10}{lab+" med":>10}' for lab in LABS)+f'{"ref median":>12}{"med median":>12}{"r4 ref":>9}{"r4 med":>9}{"tot med":>9}  verdict'
out.append(hdr)
rows={}
for sp in sorted(s5):
    cells=[]
    for lab in LABS:
        c=s5[sp].get(lab)
        cells+= [fl(c['ref']),fl(c['med'])] if c else ['','']
    ref=mid([s5[sp][l]['ref'] for l in s5[sp]]); med=mid([s5[sp][l]['med'] for l in s5[sp]])
    r4=mid([s4[sp][l]['ref'] for l in s4.get(sp,{})]); r4m=mid([s4[sp][l]['med'] for l in s4.get(sp,{})])
    tot=mid([s5[sp][l]['tot'] for l in s5[sp]])
    v,why=verdict(sp,ref,med)
    rows[sp]=(ref,med,v,why)
    n='/'.join(str(s5[sp][l]['n']) for l in LABS if l in s5[sp])
    out.append(f'{sp:22}{n:>3} '+''.join(f'{c:>10}' for c in cells)+f'{fl(ref):>12}{fl(med):>12}{fl(r4):>9}{fl(r4m):>9}{(fl(tot) if sp in HEAL else ""):>9}  {v}')
out.append('')
fails=[sp for sp in rows if rows[sp][2]=='FAIL']
out.append('Failing specs: '+(', '.join(fails) or 'none'))
out.append('')
out.append('Gap per spec in k/s, mean per copy (damage specs: reference damage minus ours, Arms: raid finder median minus ours; healers: healing the reference share would give at our raid healing minus ours); sorted')
gaps=[]
for sp in s5:
    cs=s5[sp].values()
    g=sum((c['mgap'] if sp==ARMS else c['gap']) for c in cs)/len(s5[sp])
    gaps.append((g,sp))
for g,sp in sorted(gaps,reverse=True):
    out.append(f'  {sp:22}{g:8.1f}   {rows[sp][2]}')
out.append('')
for sp in fails:
    kind='healing' if sp in HEAL else 'damage'
    agg=defaultdict(lambda:[0.0,0.0]); nb=0
    for lab in LABS:
        for b in d5[lab]['bots'].values():
            if b['spec']!=sp: continue
            nb+=1
            for nm,k,ps,rps in b['ab']:
                if k==kind: agg[nm][0]+=ps; agg[nm][1]+=rps
    out.append(f'Top 3 abilities by {kind} lost: {sp} ({nb} bot-copies; k/s per bot, mean over bot-copies; reference = the bot\'s own reference player; lost = reference - ours)')
    out.append(f'  {"ability":28}{"ours k/s":>10}{"ref k/s":>10}{"lost k/s":>10}')
    for nm,(o,r) in sorted(agg.items(),key=lambda kv:-(kv[1][1]-kv[1][0]))[:3]:
        out.append(f'  {nm:28}{o/nb/1000:>10.2f}{r/nb/1000:>10.2f}{(r-o)/nb/1000:>10.2f}')
    out.append('')
open('summary.txt','w').write('\n'.join(out)+'\n')
print('\n'.join(out))
