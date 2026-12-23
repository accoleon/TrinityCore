import sys,json,collections as C
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903nz/tree/docs/evidence/i1903al'); import recon
w=recon.wcllib.GuardedWcl(recon.CACHE,offline=False,reserve=300,wait=False,log=print)
for c,f in(('nMqTCFLx9XH31vG6',14),('Rq8vjW6TXLaMwYPA',1),('h3NJMkq9LdvpRKfw',1),('87RHznXKB94bpfDg',57)):
    ev=recon.events(w,c,f,'Debuffs','Friendlies',extra=', abilityID: 1238247')
    ca=recon.events(w,c,f,'Casts','Enemies',extra=', abilityID: 1238247')
    s=C.Counter((e['type'],e.get('stack')) for e in ev); ap=[e['timestamp'] for e in ev if e['type']=='applydebuff']; rm=[e['timestamp'] for e in ev if e['type']=='removedebuff']
    up=0;o=None
    for e in ev:
        if e['type']=='applydebuff': o=e['timestamp']
        if e['type']=='removedebuff' and o: up+=e['timestamp']-o; o=None
    print(c,s.most_common(12),'uptime s',up/1000,'casts',len(ca), 'targets',C.Counter(e['targetID'] for e in ev).most_common(3))
