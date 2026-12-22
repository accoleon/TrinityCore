"""Candidate table: candidates.tsv. Lists A (proc charges and stacks) and B (attribute 16 rows), retail walk, our row and script, verdict."""
import sys; sys.path.insert(0,'/tmp/fg')
from candlist import *
OK1=set("135700 53390 191634 191877 263725 264571 117828 1253591 435615 52437 1300219 44544 114255 116680 195181 1262830 1216314 195627 116768 441416 1263962 391401 1279437 1263382 359618".split())
WH=set("386633 470077 390787 273947 393951 59052 393931 1265399 1259486 395006 453329 390617 198300".split())
FIX={'1267089':'fixed: one stack a cast','73685':'fixed: spent by the next Riptide, Chain Heal or Healing Wave','369299':'fixed: one stack a cast','1261189':'fixed: one stack a Cleave, starts at 2','437121':'fixed: one stack a Bloodthirst or Shield Slam, starts at 2','390993':'fixed: one stack a Prayer of Healing','392536':'fixed: attribute 16 removed, a passive talent','382245':'fixed: row moved to the buff 1264297','386652':'retail loses all stacks at once (5 to 0); not applied by ours'}
UNK=set("108839 386029 445206 372152 390636 409479 394412 145252 423765 138217 216172 236502 366779".split())
NA=set("387154 394203 457167 417282 327510 182104 1266308 446334 334581".split())
def verdict(k,log):
    if k in FIX: return FIX[k]
    if k in OK1: return 'right: one stack a cast'
    if k in WH: return 'right: whole aura'
    if k in NA: return 'not applied by ours (missing talent effect); unchanged'
    if k in UNK: return 'unknown, unchanged'
    if k=='1291484': return 'handled by its script'
    if k in('1282520','1298395'): return 'a creature debuff, no player buff'
    if k=='387178': return 'handled by its script'
    if k in('23920','132158'): return 'one stack only in the logs, right'
    if not log:
        r=procs(int(k)) or ''
        a=int(r.split()[1]) if r.startswith('attr') else -1
        return 'unknown (no cached log), unchanged; ours: '+('one stack a proc' if a>=0 and a&16 else 'whole aura' if a>=0 else 'script' if S.get(int(k)) else 'no row')
    return ('right: one stack a cast' if k in('85739','373183','472433') else 'one stack only in the logs, unchanged')
if __name__=='__main__':
    import re
    out=open(sys.argv[1],'w'); sec=''
    print('list','spell','name','class','client charges/stacks','our row','script','retail in the cached logs','verdict',sep='\t',file=out); C=collections.Counter()
    done=set()
    for l in open('/tmp/fg/list.txt'):
        if l.startswith('##'): sec=l.split()[1]; continue
        f=[x.strip() for x in l.rstrip('\n').split(' | ')]
        if len(f)<4: continue
        g=lambda k:f[f.index(k)+1] if k in f else ''
        v=verdict(f[0],g('LOG') not in('None','')); C[v]+=1; done.add(f[0])
        print(sec,f[0],f[1],f[2],f[3],g('ROW'),g('SCR'),g('LOG'),v,sep='\t',file=out)
    for k in set(FIX)-done:
        s=int(k); print('+',k,name.get(s),'','ch%d/cum%d'%opt[s][:2] if opt.get(s) else '',procs(s),S.get(s),retail(s),FIX[k],sep='\t',file=out)
    print(C)
