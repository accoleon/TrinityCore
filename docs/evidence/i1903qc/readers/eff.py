import sys,collections as C;sys.path.insert(0,'readers')
from mj import load
for d in('po','no'):
  for P in load(d):
    first={};last={};dead={};who=C.Counter();amt=C.Counter()
    hits=C.Counter();cast=C.defaultdict(list);mx=C.defaultdict(list)
    for e in P['ev']:
        q=e[4]
        if e[2]=='damage' and e[3]=='done' and q['target_entry']==245567:
            g=q['target_guid'][-5:];first.setdefault(g,e[0]);last[g]=e[0];amt[P['mem'][e[1]]]+=q['amount']
            if q['killed']:dead[g]=e[0]
        if e[3] in('enemy_cast','enemy_cast_begin') and q.get('caster_entry')==245567: cast[(q['caster_guid'],q['spell'])].append(round(e[0]))
        if e[3]=='taken' and q['source_entry']==245567: hits[(q['spell'],q['kind'])]+=1
    print(d,P['s'],P['lv'],'struck',len(first),'killed',len(dead),'life med',sorted(round(dead[g]-first[g],1) for g in dead)[len(dead)//2] if dead else None,'casters',len({k[0] for k in cast}),{k[1] for k in cast},dict(hits),{k:v//1000 for k,v in amt.items()})
    if P['s'] in('bc','ba'):
        for k,v in list(cast.items())[:60]: print('   ',k,v)
