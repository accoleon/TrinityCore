"""joinchance.py: every gather that creatures outside its plan joined (summons and bosses aside): the projection of what it drew, and with the joiners."""
from gproj import *
R='/home/accoleon/wowmidnight-runtime/evidence/i1903qr/work/p/'
import collections as C
tot=C.defaultdict(lambda:[0,0,0]); 
for o in J:
    lv=o['lv']; ex=[x for x in o['extra'] if x[3]!='summon']; k='boss' if o['boss'] else 'joined' if ex else 'alone'; q=tot[lv,k]; q[0]+=1; q[1]+=len(o['died']); q[2]+=bool(o['died'])
    if not ex or o['boss']: continue
    P=pickle.load(open(R+o['key']+'.pkl','rb')); d=row(o['key'],o['t'])
    own=[e[4]['entry'] for e in P['ev'] if e[2]=='pull' and e[3]=='engaged' and o['t']-1<=e[0]<=o['t']+90 and e[4].get('in_pack')]
    try:
        a=project(L,o['key'],d,[T(lv,e,0,0,None,1) for e in own],10,burst=0.) if own else dict(x=0,kill=0); b=project(L,o['key'],d,[T(lv,e,0,0,None,1) for e in own+[x[1] for x in ex]],10,burst=0.)
        s='drawn %2d chance %.2f kill %3.0f -> with %d joined %.2f kill %3.0f'%(len(own),a['x'],a['kill'],len(ex),b['x'],b['kill'])
    except KeyError as x: s='no rates for %s'%x
    print(o['key'],'+%d'%lv,'%5d'%o['t'],s,'|',C.Counter(x[3].split()[0] for x in ex).most_common(),'| died',len(o['died']))
for k,v in sorted(tot.items()): print('+%d %s: %d pulls and gathers, %d deaths, in %d of them'%(*k,*v))
