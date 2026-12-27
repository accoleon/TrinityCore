"""fetch.py: the prison roots (every root/debuff named Glacial Tomb) and all friendly casts, heals of the 18 logs' ridge, into logs/root-RUN.pkl."""
import base,json,pickle,sys,pathlib,collections as C
W=base.W
RUNS=json.load(open(W+'logs/logs.json'));m=base.MC();ch=m.WclCache(pathlib.Path('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs'))
for run in (sys.argv[1:] or RUNS):
    S=pickle.load(open(W+f'logs/log-{run}.pkl','rb'));r=m.resolve_ref(run,ch);ow=r.owner()
    ev=lambda d,h:r.events(d,h,S['from']-15,S['to']+5,check=False)
    A={k for k,v in S['names'].items() if 'Glacial Tomb' in str(v)}
    root=[(r.fs(e['timestamp']),e['type'],e.get('targetID'),e['abilityGameID']) for e in ev('Debuffs','Friendlies') if e.get('abilityGameID') in A]
    heal=[(r.fs(e['timestamp']),ow.get(e.get('sourceID'),e.get('sourceID')),e.get('targetID'),e['abilityGameID'],e.get('amount',0)) for e in ev('Healing','Friendlies') if e['type']=='heal' and e.get('targetID') in S['members']]
    pickle.dump(dict(root=root,heal=heal),open(W+f'logs/root-{run}.pkl','wb'));print(run,RUNS[run][0],len(root),C.Counter((x[1],x[3]) for x in root),len(heal),flush=True)
