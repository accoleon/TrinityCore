"""table.py PKL...: the healer -10 to +60 s: every cast with target and target health where known, for three references and per party; and a count table."""
import sys; sys.path.insert(0,'rd')
from common import *
from names import N as DB2
from lib import ref
ALL={77472:'Healing Wave',188443:'Chain Lightning',470411:'Flame Shock'}
full='-v' in sys.argv; files=[a for a in sys.argv[1:] if a!='-v']; rows={}
def nm(s,ab={}):
    r=ab.get(s) or ALL.get(s) or DB2(s) or str(s)
    return ALL.get(s) or str(s) if r.isdigit() else r
for k,T0 in (("26582959",31),("27596246",37),("27700909",36)):
    r=ref(k); pl=r.players(); ACT,AB=r.master(); h=[a for a,p in pl.items() if p['role']=='healer'][0]
    who={a:('tank' if v['role']=='tank' else 'healer' if v['role']=='healer' else v['spec'].split('-')[-1]) for a,v in pl.items()}
    ALL.update({a:n for a,n in AB.items() if n}); L=[]; hp={}
    ev=[('c',e) for e in r.events('Casts','Friendlies',check=False)]+[('t',e) for e in r.events('DamageTaken','Friendlies',check=False)]+[('h',e) for e in r.events('Healing','Friendlies',check=False)]
    for z,e in sorted(ev,key=lambda v:v[1]['timestamp']):
        t=r.fs(e['timestamp'])-T0
        if z!='c':
            if e.get('maxHitPoints') and e.get('resourceActor')==2 and e.get('targetID') in who: hp[e['targetID']]=round(100*e['hitPoints']/e['maxHitPoints'])
            continue
        if e.get('sourceID')==h and e.get('type')=='cast' and -10<=t<=60: L.append((round(t,1),nm(e['abilityGameID'],AB),who.get(e.get('targetID'),''),hp.get(e.get('targetID')) if e.get('targetID') in who else None))
    rows[k]=L
for f in files:
    for n,P in pickle.load(open(f,'rb')).items():
        hp=C.defaultdict(list)
        for x in P['taken']:
            if x[8] and x[11] is not None: hp[x[1]].append((x[0],round(100*x[11]/x[8])))
        end=min([60]+[t for t,m,_ in P.get('deaths',[]) if m=='healer']); L=[]; last=None
        seen=[(s,sp,te,tn) for s,m,sp,te,tn,_ in P['casts'] if m=='healer']
        # a totem's cast has no verified effect: it is in the rotation's own rows
        for s,m,k,d in P['other']:
            if m=='healer' and k=='rotation.cast_unverified' and d.get('why','').startswith('no observable'): seen.append((s,d['spell'],None,None))
        for s,sp,te,tn in sorted(seen,key=lambda v:v[0]):
            if not -10<=s<=end: continue
            w=CODE.get((tn or '')[:4],'') ; L.append((round(s,1),nm(sp),w,([v for u,v in hp[w] if u<=s] or [None])[-1] if w else None))
        rows[n]=L
names=C.Counter(a for L in rows.values() for _,a,_,_ in L)
print('casts -10 to +60 (or the healer\'s death)'); print('%-26s'%'',' '.join('%5s'%k[-5:] for k in rows))
for a,_ in names.most_common(34): print('%-26s'%a[:26],' '.join('%5d'%sum(1 for v in L if v[1]==a) for L in rows.values()))
print('%-26s'%'all',' '.join('%5d'%len(L) for L in rows.values()))
for w in ('healer','tank',None): print('%-26s'%('heals on '+(w or 'the others')),' '.join('%5d'%sum(1 for v in L if (v[2]==w if w else v[2] not in('','healer','tank'))) for L in rows.values()))
if full:
    for k,L in rows.items(): print('\n==',k); print('; '.join(f"{t} {a}"+(f" > {w}"+(f" {h}%" if h is not None else '') if w else '') for t,a,w,h in L))
