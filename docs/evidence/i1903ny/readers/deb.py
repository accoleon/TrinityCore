import pickle,glob,statistics as st
from collections import Counter
for p in sorted(glob.glob('/tmp/ny-pk/**/*.pkl',recursive=True)):
    D=pickle.load(open(p,'rb'))
    ap={};n=0;d=[];dur=[];no=0
    ticks={}
    for e in D['DamageTakenF']:
        if e.get('abilityGameID')==1235405: ticks.setdefault(e['targetID'],[]).append(e['timestamp'])
    for e in D['DebuffsF']:
        if e.get('abilityGameID')!=1235405: continue
        if e['type']=='applydebuff': ap[e['targetID']]=e['timestamp']
        elif e['type']=='removedebuff' and e['targetID'] in ap:
            a=ap.pop(e['targetID']); w=[t for t in ticks.get(e['targetID'],[]) if a-20<=t<=e['timestamp']+20]
            dur.append(e['timestamp']-a); n+=1
            if w: d.append(w[0]-a)
            else: no+=1
    print(p.split('/')[-1],'applications',n,'without a tick',no,'first tick ms',sorted(d)[:8],'dur median',st.median(dur) if dur else None, sorted(dur)[-5:])
