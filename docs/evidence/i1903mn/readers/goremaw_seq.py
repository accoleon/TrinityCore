#!/usr/bin/env python3
"""goremaw_seq.py: the two casts before and three after each logged Goremaw's Bite, and how long it stood ready."""
import sys
import collections as C
from abil import refs, mpc
ab={196819:'Evis',319175:'BP',280719:'SecT',441776:'CdG',426591:'GORE',185313:'DANCE',121471:'BLADES',53:'BS',185438:'SS',197835:'Storm',315496:'SnD',1856:'Van'}
pre=C.Counter(); before=C.Counter(); wait=[]; cp=C.Counter()
for rid,r,end in refs(['26968381','26976463','27177711','27217303','27263458','27596246']):
    for a,p in r.players().items():
        if p['spec']!='Rogue-Subtlety': continue
        ev=sorted((r.fs(e['timestamp']),e['abilityGameID'],e.get('classResources')) for e in r.events('Casts','Friendlies',0,end) if e.get('sourceID')==a and e['type']=='cast' and e['abilityGameID'] in ab)
        ev=[x for i,x in enumerate(ev) if not(i and ev[i-1][1]==x[1] and x[0]-ev[i-1][0]<.3)]
        if rid=='26968381': print([x[2] for x in ev if x[1]==426591][:3])
        last=None; n=0
        for i,(t,s,c) in enumerate(ev):
            if s!=426591: continue
            pre[' '.join(ab[x[1]] for x in ev[max(0,i-2):i+4])]+=1
            k=0
            for x in reversed(ev[:i]):
                if x[1] in (196819,319175,280719,441776,315496): break
                k+=x[1] in(53,185438,197835)
            before[k]+=1
            if last is not None: wait.append(t-last-45)
            last=t
print(pre.most_common(22)); print('builders since the last finisher',sorted(before.items())); w=sorted(wait); print('wait past 45 s',[round(w[int(len(w)*q)],1) for q in(.1,.25,.5,.75,.9)])
