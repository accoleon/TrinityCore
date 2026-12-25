"""Shared by the second-gather readers: the archive's keys, the log's casts and damage, and the log's best 15 s."""
import sys,pickle,bisect,json,math,collections as C,statistics as st,os
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903nr/tree/docs/evidence/i1903nr-relief/readers')
from common import *
refs={str(r['run']):r for r in pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nm-spirit/work/refs.pkl','rb'))}
casts={str(k):v for k,v in pickle.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'casts.pkl'),'rb')).items()}
ROUTES=['23320902','23351536','24460440','24953478','27677950']
SPEC={71:'Warrior-Arms',62:'Mage-Arcane',261:'Rogue-Subtlety',262:'Shaman-Elemental',263:'Shaman-Enhancement',255:'Hunter-Survival',265:'Warlock-Affliction',266:'Warlock-Demonology'}
def logbest(run,n=15,a0=85,b0=215):
    ev=sorted((e[0],e[1]) for u in refs[run]['U'].values() for e in u['ev'] if a0<=e[0]<b0); T=[e[0] for e in ev]; S=[0]
    for e in ev: S.append(S[-1]+e[1])
    return max((S[bisect.bisect(T,a+n)]-S[bisect.bisect(T,a)],a) for a in range(a0,b0-n))
def gathered(c,run,M):
    return [t for t, in c.execute("select t from event_row where run_id=? and type='chain' and payload like '%%\"result\":\"gathered\"%%' and guid in (%s) order by t"%','.join(map(str,M)),(run,))]
# The names looked up so far, kept beside the archives: one lookup starts a process.
_NAMES=os.path.join(os.path.dirname(os.path.abspath(__file__)),'names.json'); _known=json.load(open(_NAMES)) if os.path.exists(_NAMES) else {}
_lookup=spell
def spell(i):
    if str(i) not in _known:
        _known[str(i)]=_lookup(i); json.dump(_known,open(_NAMES,'w'))
    return _known[str(i)]
