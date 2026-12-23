import pickle,collections
X=pickle.load(open('norm.pkl','rb')); O=pickle.load(open('ref24.pkl','rb'))
from q1 import fold
C=collections.Counter(); per=collections.defaultdict(collections.Counter)
use=[]
for q,o in zip(X,O):
    a=o['a']; nm={k:v for k,v in o['spec'].items()}
    for c in fold(q):
        if c['disp'] or c['why']!='removedebuff': continue
        dur=c['e']-c['st'][-1][0]
        cs=[(x['m'],x['s'],round(x['t']-c['e'],2)) for x in q['cast'] if abs(x['t']-c['e'])<.25 and (x['m']==c['m'] or x['s'] in(1022,4987,642))]
        bf=[(e['abilityGameID'],e['type']) for e in o['ev']['Buffs/F'] if e.get('targetID') in nm and abs((e['timestamp']-a)/1000-c['e'])<.12 and {'Elemental':'Elem','Subtlety':'Subt'}.get(nm[e['targetID']],nm[e['targetID']])==c['m'] and e['type']=='applybuff']
        use.append((q['id'],c['m'],round(c['s'],1),round(c['e'],1),max(n for t,n in c['st']),'since last stack %.1f'%dur,cs,[b[0] for b in bf]))
for u in use: print(*u)
