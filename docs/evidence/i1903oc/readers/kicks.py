import sys,importlib.util,importlib.machinery,collections as C,pickle
sys.argv=['x']; W='/home/accoleon/wowmidnight/'
sys.path[:0]=[W+'tools/lib',W+'tools/mplus-compare']
l=importlib.machinery.SourceFileLoader('mc',W+'tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); mc=importlib.util.module_from_spec(s); sys.modules['mc']=mc; l.exec_module(mc)
from parts import log
refs={r['run']:r for r in pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nm-spirit/work/refs.pkl','rb'))}
cache=mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')
for rid in(23320902,24460440,23351536,24953478,26968381):
    r=mc.resolve_ref(str(rid),cache); act,ab=r.master(); pl=r.players()
    b=log('blood' if rid==26968381 else f'log-{rid}',refs)['b']; a,z=b[2],b[3]
    nm=lambda a:(lambda v:v.get('name') if isinstance(v,dict) else v)(ab.get(a,a))
    print('##',rid,round(a),round(z))
    c=C.Counter(); times=C.defaultdict(list)
    for e in r.events('Casts','Enemies',check=False):
        t=r.fs(e['timestamp'])
        if a<=t<=z: k=(act.get(e['sourceID'],{}).get('name'),nm(e['abilityGameID']),e['abilityGameID'],e['type']); c[k]+=1; times[k].append(round(t-a))
    for k,n in c.most_common(): print('  ',n,k, times[k][:30] if 'Cryo' in str(k) else '')
    for e in r.events('Interrupts','Friendlies',check=False):
        t=r.fs(e['timestamp'])
        if a<=t<=z: c[('INT',nm(e.get('extraAbilityGameID')),e.get('extraAbilityGameID'),nm(e['abilityGameID']))]+=1
    print('  INT',[(k[1:],n) for k,n in c.items() if k[0]=='INT'])
