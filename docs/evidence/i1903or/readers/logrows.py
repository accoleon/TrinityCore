from lib import *
import collections as C,bisect,pickle
SP={19750:'FoL',82326:'HL',85673:'WoG',415091:'SotR',20473:'HS',275773:'J',1241413:'HoW',432472:'Arm',432459:'Arm',633:'LoH',4987:'Cl',85222:'LoD',24275:'HoW',156322:'EF'}
def load(i):
    r=mc.resolve_ref(i,cache); pl=r.players(); j=json.load(open(glob.glob(W+f'docs/reference/mplus/*/{i}.json')[0]))
    hp=next(g for g,p in pl.items() if p['spec']=='Paladin-Holy'); tk=next(g for g,p in pl.items() if p['role']=='tank')
    H=C.defaultdict(list); M={}; src=[]; 
    for t in('Casts','Healing','DamageTaken','DamageDone'):
        for e in r.events(t,'Friendlies',check=False):
            who=e.get('sourceID') if e.get('resourceActor')==1 else e.get('targetID') if e.get('resourceActor')==2 else None
            if who in pl and e.get('maxHitPoints'): H[who].append((r.fs(e['timestamp']),100*e['hitPoints']/e['maxHitPoints'],e['maxHitPoints']))
            if t=='DamageTaken' and e.get('targetID') in pl and e.get('sourceID') not in pl: src.append((r.fs(e['timestamp']),(e.get('sourceID'),e.get('sourceInstance')),e['targetID']))
    for g in H: H[g].sort(key=lambda x:x[0])
    src.sort(key=lambda x:x[0]); ST=[s[0] for s in src]
    A=C.defaultdict(list)
    for e in r.events('Buffs','Friendlies',check=False):
        if e.get('sourceID')==hp or e.get('targetID')==hp: A[e['targetID'],e['abilityGameID']].append((r.fs(e['timestamp']),e['type'],e.get('stack')))
    def has(g,a,t):
        s=False
        for x,ty,k in A.get((g,a),()):
            if x>t-0.02: break
            s='remove' not in ty or 'stack' in ty
        return s
    def at(g,t):
        L=H[g]; k=bisect.bisect_right(L,t-0.001,key=lambda x:x[0])-1
        return L[k][1] if k>=0 else 100.
    boss=[(p['fight_start_s']+j['clock']['fight_start_minus_run_start_s'],p['fight_end_s']+j['clock']['fight_start_minus_run_start_s']) for p in j['pulls']]
    rows=[]; beg=None; power=None
    for e in sorted((e for e in r.events('Casts','Friendlies',check=False) if e.get('sourceID')==hp),key=lambda e:e['timestamp']):
        s=SP.get(e['abilityGameID']); t=r.fs(e['timestamp'])
        if not s: continue
        if e['type']=='begincast': beg=(s,t); continue
        if e['type']!='cast': continue
        t0=beg[1] if beg and beg[0]==s and 0<=t-beg[1]<3 else t; beg=None
        p9=next((c for c in e.get('classResources',[]) if c['type']==9),None)
        dp=has(hp,223819,t); iol=has(hp,54149,t0)
        if s in('WoG','SotR','LoD'):
            if p9: power=p9['amount']
            before=power
            after=max(0,(power or 0)-(0 if dp else 3))
        else:
            before=power; g={'FoL':1,'HL':1,'HS':1,'J':2 if iol else 1,'HoW':2 if iol else 1,'Arm':3}.get(s,0); after=min(5,(power or 0)+g) if power is not None else None
        power=after
        n=len({x[1] for x in src[bisect.bisect_left(ST,t0-4):bisect.bisect_right(ST,t0+1)]})
        mana=next((c['amount']/c['max'] for c in e.get('classResources',[]) if c['type']==0),None)
        hpn={g:at(g,t0) for g in pl}; low=min(hpn,key=hpn.get); tg=e.get('targetID')
        rows.append(dict(t=t0,te=t,s=s,tg=('tank' if tg==tk else 'self' if tg==hp or (tg in(None,-1)) else 'other' if tg in pl else 'enemy'),thp=hpn.get(hp if tg in(-1,None) else tg),tank=hpn[tk],self=hpn[hp],low=hpn[low],loww='tank' if low==tk else 'self' if low==hp else 'other',p=before,iol=iol,dp=dp,aw=has(hp,31884,t0),hod=has(hp,414273,t0),n=n,mana=mana,boss=any(a-2<=t0<=b+2 for a,b in boss),bol=bool(tg in pl and has(tg,53563,t0)),bof=bool(tg in pl and has(tg,156910,t0)),bos=bool(tg in pl and has(tg,1244893,t0)),tgid=tg))
    return dict(rows=rows,H=H,A=dict(A),pl=pl,hp=hp,tk=tk,boss=boss)
if __name__=='__main__':
    D={i:load(i) for i in pal()}
    pickle.dump(D,open('logs.pkl','wb'))
    for i,d in D.items(): print(i,len(d['rows']),sum(1 for x in d['rows'] if not x['boss'] and x['n']>=4),{g:len(v) for g,v in d['H'].items()},d['boss'])
