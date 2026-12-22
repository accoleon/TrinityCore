"""eff.py: every Starvation Effigy before The Hoardmonger: life, begun and completed hungers, damage dealers, first hit; hunger applied to members"""
import sys,statistics as S; from norm import *; from feasts import hoard
EF,SP,HUN=245567,245855,1238801
q=lambda v,p:sorted(v)[int(p*(len(v)-1))] if v else float('nan')
for a in sys.argv[1:]:
    tag,lvl=a.split(':'); L=[];never=0;n=0;st=[];old=0;oldh=0;allh=0;fh=[];who=C.Counter();who_n=0;late=[];spd=[];sl=[];stk=C.Counter()
    for r in (logs() if tag=='logs' else ours(tag)):
        if tag!='logs' and r['level']!=int(lvl): continue
        H=hoard(r)
        summ=sorted(c[0] for c in r['C'] if c[3]==1238760 and c[0]<H)
        bg=C.defaultdict(list);cp=C.defaultdict(list)
        for b in r['B']:
            if b[3]==HUN: bg[b[1],b[2]].append(b[0])
        for b in r['C']:
            if b[3]==HUN: cp[b[1],b[2]].append(b[0])
        E={k for k in list(bg)+list(cp)+list(r['don']) if k[0]==EF}
        for k in sorted(E,key=lambda k:min(bg.get(k,[1e9])+[x[0] for x in r['don'].get(k,[])])):
            t0=min(bg.get(k,[1e9])+[x[0] for x in r['don'].get(k,[])]); 
            if t0>H: continue
            s=[x for x in summ if x<=t0+.3]; s0=s[-1] if s and t0-s[-1]<8 else t0
            n+=1; d=r['killed'].get(k); hs=[x[0] for x in r['don'].get(k,[])]
            if d is None: never+=1
            else: L.append(d-s0)
            if hs: fh.append(min(hs)-s0)
            allh+=len(cp[k]); late.append(len(cp[k])); o=[x for x in cp[k] if x-s0>25]; old+=bool(o); oldh+=len(o)
        for x in r['aura']:
            if x[3]==HUN and x[2] in('applydebuff','applydebuffstack') and x[0]<H: stk[x[5] or 1]+=1
        sp=[(min(x[0] for x in v),r['killed'].get(k)) for k,v in r['don'].items() if k[0]==SP and min(x[0] for x in v)<H]
        sl+=[d-s for s,d in sp if d]
    print(a,'effigies',n,'never killed',never,'| life s 25/50/75/90',[round(q(L,p),1) for p in(.25,.5,.75,.9)],'| first hit after',[round(q(fh,p),1) for p in(.25,.5,.75)],'| hungers completed an effigy',C.Counter(late).most_common(8),'mean %.2f'%S.mean(late),'| effigies that cast past 25 s of life',old,'their hungers',oldh,'| applied stacks',sorted(stk.items()),'| Spirit life',[round(q(sl,p)) for p in(.25,.5,.75)],len(sl))
