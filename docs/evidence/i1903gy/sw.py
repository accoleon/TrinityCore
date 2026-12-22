"""Creatures that swing at a member between the draw's start and stand+20 s: how each got there."""
from g import *
import collections as C
PROC={1310088,1310209,1286970}
tot=C.Counter(); 
for q in gathers():
    R=q['R'];M=q['p']['members'];tk=q['tank'];t0=q['t0']
    e=min(q['end'],t0+45); fd=q['deaths'][0][0] if q['deaths'] else 1e9
    th={};mh={};eng={};sw=C.defaultdict(list)
    for t,g,k,x,y,d in R:
        if t<t0-1 or t>e: continue
        if k=='damage.done' and d.get('target_guid'):
            (th if g==tk else mh).setdefault(d['target_guid'],(t,d['spell'],M[g]))
        if k=='pull.engaged': eng.setdefault(d['guid'],(t,d['victim'][:4]))
        if k=='damage.taken' and d['kind']=='melee' and g!=tk and d.get('source_guid','').startswith('Creature'): sw[d['source_guid']].append((t,M[g],d['source']))
    c=C.Counter()
    for gid,L in sw.items():
        a=L[0][0]; hm=mh.get(gid,(9e9,0,''));ht=th.get(gid,(9e9,0,''))
        if a>fd: continue
        if ht[0]<=a: r='tank_hit_first' if ht[0]<hm[0] else 'member_first_then_tank'
        elif hm[0]<=a+.05: r='member_proc' if hm[1] in PROC else 'member_spell'
        else: r='unhit(heal/aggro)'
        c[r]+=1; tot[(q['i'],r)]+=1
    print(q['run'],q['party'],q['i'],'creatures on members',sum(c.values()),dict(c),'engaged',len(eng),'tank never hit by e',sum(1 for z in eng if z not in th))
print(sorted(tot.items()))
