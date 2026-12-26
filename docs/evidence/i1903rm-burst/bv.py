import sys,importlib.machinery,importlib.util
sys.path.insert(0,'/home/accoleon/wowmidnight/tools/mplus-compare')
l=importlib.machinery.SourceFileLoader("mpc",'/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare')
s=importlib.util.spec_from_loader("mpc",l); m=importlib.util.module_from_spec(s); l.exec_module(m)
ref=m.resolve_ref('23320902',m.WclCache(m.runtime_root()/"cache"/"warcraftlogs"))
pid=[a for a,p in ref.players().items() if p['spec']=='Priest-Holy'][0]
ev=[e for e in ref.events('DamageDone','Friendlies') if e['type']=='damage' and e.get('sourceID')==pid and e['abilityGameID'] in (400370,14914)]
hf=[e for e in ev if e['abilityGameID']==14914 and not e.get('tick')]
n=0
import collections
R=collections.defaultdict(list)
for h in hf:
    b=[e for e in ev if e['abilityGameID']==400370 and 0<=e['timestamp']-h['timestamp']<=300]
    if not b: 
        continue
    amt=h['amount']+h.get('absorbed',0)
    un=h.get('unmitigatedAmount')
    same=any(e['targetID']==h['targetID'] and e.get('targetInstance')==h.get('targetInstance') for e in b)
    n+=1
    for e in b: R[len(b)].append((e.get('unmitigatedAmount') or 0)/(un or 1))
    if n<14: print(ref.fs(h['timestamp']),'HF',amt,un,h.get('hitType'),'BV n',len(b),'main hit',same,[(e['timestamp']-h['timestamp'],e['amount'],e.get('unmitigatedAmount'),e.get('hitType')) for e in b][:4])
print(len(hf),n,{k:(len(v),round(sorted(v)[len(v)//2],3)) for k,v in sorted(R.items())})
