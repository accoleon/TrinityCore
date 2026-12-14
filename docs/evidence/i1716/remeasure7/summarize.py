#!/usr/bin/env python3
"""Builds summary.txt for remeasure 6 from the telemetry outputs in this directory (run from here).
Reads ../remeasure6/summary.txt for the remeasure 6 numbers. Eight copies: <roster>-a = wave A, <roster>-b = wave B (c-y-b is the re-pull cy-w).
Damage specs: ratio = summed dps ours / summed dps of the reference player. The Devourer is judged against the representative
player aZvACfgMB32thFwY#7 (<lab>-rep-ref-players.txt of the cx and cy copies); its ratio to Zalam (Qd8PDF6ZC7MtLWXG#22) is printed beside.
Healer specs: ratio = summed raw healing per second (effective + overheal, absorbs included) ours / their reference players'
(<lab>-rawheal.json from rawheal.py); the raid healing share ratio and the total effective healing ratio are diagnostics."""
import json, os, re, statistics, sys
from collections import defaultdict
HEAL={'Druid-Restoration','Monk-Mistweaver','Paladin-Holy','Priest-Discipline','Priest-Holy','Shaman-Restoration','Evoker-Preservation'}
ARMS='Warrior-Arms'; DEV='DemonHunter-Devourer'
LABS=['c-x-a','c-x-b','c-y-a','c-y-b','d-p-a','d-p-b','d-q-a','d-q-b']
def num(t):
    try: float(t); return True
    except ValueError: return False
def parse_bots(ref):
    bots={}
    sec=ref.split('Each bot against its own reference player')[1]
    for m in re.finditer(r'^(\w+)\s+(\S+)\s+against (.+?)\s+\(item level ([\d.]+) / ([\d.]+)\)\n(.*?)(?=^\w+\s+\S+\s+against |\Z)',sec,re.S|re.M):
        n,spec,rl,il,ril,body=m.groups()
        a=re.search(r'damage ([\d.]+) / ([\d.]+) k/s\s+healing ([\d.]+) / ([\d.]+) k/s',body)
        ab=[]; cols=None
        for l in body.split('\n'):
            if l.startswith('ability '):
                # right-aligned columns: per_s and ref_per_s end where their header words end
                e1=l.index(' per_s')+6; e2=l.index(' ref_per_s')+10; e0=l.index(' ratio ')+6
                cols=(e0,e1,e2); continue
            mm=re.match(r'^(.+?)\s{2,}(damage|healing)\s+(.*)$',l)
            if not mm or cols is None: continue
            try: ps=float(l[cols[0]:cols[1]]); rps=float(l[cols[1]:cols[2]])
            except ValueError: continue
            ab.append((mm.group(1),mm.group(2),ps,rps))
        bots[n]=dict(spec=spec,dmg=float(a.group(1)),rdmg=float(a.group(2)),heal=float(a.group(3)),rheal=float(a.group(4)),ab=ab)
    return bots
def load(d='.'):
    data={};meta={}
    for lab in LABS:
        ref=open(f'{d}/{lab}-ref-players.txt').read()
        wcl=open(f'{d}/{lab}-wcl.txt').read()
        meta[lab]=re.search(r'kill time ([\d.]+) s against the reference ([\d.]+) s, band ([\d.]+) - ([\d.]+) s.*?: ([^\n]*)',ref).groups()
        enc=re.match(r'encounter (\d+):',ref).group(1)
        hp=re.search(r'^HPS\s+([\d.]+)\s+([\d.]+)',ref,re.M); raid=(float(hp.group(1)),float(hp.group(2)))
        bots=parse_bots(ref)
        rp=f'{d}/{lab}-rep-ref-players.txt'
        if os.path.exists(rp):
            for n,b in parse_bots(open(rp).read()).items():
                if b['spec']==DEV and n in bots:
                    bots[n].update(zdmg=bots[n]['dmg'],zrdmg=bots[n]['rdmg'],dmg=b['dmg'],rdmg=b['rdmg'],ab=b['ab'],rep=True)
        rw=f'{d}/{lab}-rawheal.json'
        if os.path.exists(rw):
            for n,b in json.load(open(rw))['bots'].items():
                if n in bots and 'ref_raw_per_s' in b: bots[n].update(raw=b['raw_per_s'],rraw=b['ref_raw_per_s'],eff=b['eff_per_s'],reff=b['ref_eff_per_s'])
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
                rb=[b for b in bs if 'raw' in b]
                raw=sum(b['raw'] for b in rb)/sum(b['rraw'] for b in rb) if rb else None
                out[sp][lab]=dict(ref=raw,med=med,shr=s/rs if rs else None,tot=o/r if r else None,n=len(bs),
                                  gap=(sum(b['rraw'] for b in rb)-sum(b['raw'] for b in rb))/1000 if rb else 0)
            else:
                o=sum(b['dmg'] for b in bs); r=sum(b['rdmg'] for b in bs)
                dm=[b for b in bs if 'dmed' in b]; mo=sum(b['dmg'] for b in dm); mr=sum(b['dmed'] for b in dm)/1000
                med=mo/mr if mr else None
                z=None
                if sp==DEV and all('zrdmg' in b for b in bs): z=sum(b['zdmg'] for b in bs)/sum(b['zrdmg'] for b in bs)
                out[sp][lab]=dict(ref=o/r if r else None,med=med,tot=z,n=len(bs),gap=(r-o),mgap=(mr-mo) if mr else None)
    return out
def mid(xs):
    xs=[x for x in xs if x is not None]
    return statistics.median(xs) if xs else None
def fl(x): return '' if x is None else f'{x:.2f}'+(' *' if (x<0.8 or x>1.25) else '')
def inb(x): return x is not None and 0.8<=x<=1.25
def verdict(sp,ref,med):
    if sp==ARMS: return ('pass' if inb(med) else 'FAIL','judged on the raid finder spec median')
    if sp in HEAL: return ('pass' if inb(ref) else 'FAIL','raw healing per second against the reference player')
    if sp==DEV: return ('pass' if inb(ref) else 'FAIL','against the representative player aZvACfgMB32thFwY#7')
    if inb(ref): return ('pass','within band of its reference player')
    if ref is not None and ref>1.25 and inb(med): return ('pass','above 1.25 of the reference, within band of the spec median')
    return ('FAIL','outside the band')
def r6table(path):
    """spec -> (ref median, med median) from the remeasure 6 summary rows, read from the end:
    verdict, 2 spaces, shr(7) diag(9) r5 med(9) r5 ref(9) med median(12) ref median(12)."""
    res={}
    for l in open(path):
        l=l.rstrip('\n')
        m=re.match(r'^([A-Z]\w+-\w+)\s',l)
        if not m or not (l.endswith(' pass') or l.endswith(' FAIL')): continue
        L=len(l)-4-2
        def f(a,b):
            t=l[a:b].replace('*','').strip()
            return float(t) if t else None
        try: res[m.group(1)]=(f(L-58,L-46),f(L-46,L-34))
        except ValueError: pass
    return res
d6,m6=load('.'); s6=per_spec(d6)
r5=r6table('../remeasure6/summary.txt') if os.path.exists('../remeasure6/summary.txt') else {}
out=[]
out.append("Item 1716 remeasure 7 (final): two waves of four concurrent raid finder Nek'zali raids (waveA.stage = remeasure6.stage; waveB.stage = the same four rosters with suffixes s, t, u, v; one re-pull of cy as suffix w), slice i1716m8")
out.append('')
out.append('Kill time against the reference band (clean 25-player pull of each copy)')
for lab in LABS:
    k=m6[lab]
    out.append(f'  {lab}: enc {d6[lab]["enc"]}: {k[0]} s, band {k[2]} - {k[3]} s: {k[4][:20]}')
out.append('')
out.append('Per spec. ref = ours / own reference player (damage: dps; Devourer: the representative player; healers: raw healing per second = effective + overheal, absorbs included), '
           'med = ours / raid finder spec median (healers: raid share / median share), per copy; * = outside 0.80-1.25. "r6" = remeasure 6 median (same measures). '
           'diag = healers: total effective healing ours / reference player; Devourer: ratio to Zalam. shr = healers: raid healing share ratio (diagnostic).')
hdr=f'{"spec":22}{"n":>3} '+''.join(f'{lab+" ref":>11}{lab+" med":>11}' for lab in LABS)+f'{"ref median":>12}{"med median":>12}{"r6 ref":>9}{"r6 med":>9}{"diag":>9}{"shr":>7}  verdict'
out.append(hdr)
rows={}
for sp in sorted(s6):
    cells=[]
    for lab in LABS:
        c=s6[sp].get(lab)
        cells+= [fl(c['ref']),fl(c['med'])] if c else ['','']
    ref=mid([s6[sp][l]['ref'] for l in s6[sp]]); med=mid([s6[sp][l]['med'] for l in s6[sp]])
    r5r,r5m=r5.get(sp,(None,None))
    diag=mid([s6[sp][l]['tot'] for l in s6[sp]]) if (sp in HEAL or sp==DEV) else None
    shr=mid([s6[sp][l].get('shr') for l in s6[sp]]) if sp in HEAL else None
    v,why=verdict(sp,ref,med)
    rows[sp]=(ref,med,v,why)
    n='/'.join(str(s6[sp][l]['n']) for l in LABS if l in s6[sp])
    out.append(f'{sp:22}{n:>3} '+''.join(f'{c:>11}' for c in cells)+f'{fl(ref):>12}{fl(med):>12}{fl(r5r):>9}{fl(r5m):>9}{(f"{diag:.2f}" if diag is not None else ""):>9}{(f"{shr:.2f}" if shr is not None else ""):>7}  {v}')
out.append('')
fails=[sp for sp in rows if rows[sp][2]=='FAIL']
out.append('Failing specs: '+(', '.join(fails) or 'none'))
out.append('')
out.append('Gap per spec in k/s, mean per copy (damage specs: reference damage minus ours, Devourer against the representative player, Arms: raid finder median minus ours; healers: reference raw healing minus ours); sorted')
gaps=[]
for sp in s6:
    cs=s6[sp].values()
    g=sum((c['mgap'] if sp==ARMS else c['gap']) for c in cs)/len(s6[sp])
    gaps.append((g,sp))
for g,sp in sorted(gaps,reverse=True):
    out.append(f'  {sp:22}{g:8.1f}   {rows[sp][2]}')
out.append('')
for sp in fails:
    kind='healing' if sp in HEAL else 'damage'
    agg=defaultdict(lambda:[0.0,0.0]); nb=0
    for lab in LABS:
        for b in d6[lab]['bots'].values():
            if b['spec']!=sp: continue
            nb+=1
            for nm,k,ps,rps in b['ab']:
                if k==kind: agg[nm][0]+=ps; agg[nm][1]+=rps
    out.append(f'Top 3 abilities by {kind} lost: {sp} ({nb} bot-copies; k/s per bot, mean over bot-copies; reference = the bot\'s own reference player; lost = reference - ours; healing rows are effective healing)')
    out.append(f'  {"ability":28}{"ours k/s":>10}{"ref k/s":>10}{"lost k/s":>10}')
    for nm,(o,r) in sorted(agg.items(),key=lambda kv:-(kv[1][1]-kv[1][0]))[:3]:
        out.append(f'  {nm:28}{o/nb/1000:>10.2f}{r/nb/1000:>10.2f}{(r-o)/nb/1000:>10.2f}')
    out.append('')
open('summary.txt','w').write('\n'.join(out)+'\n')
print('\n'.join(out))
