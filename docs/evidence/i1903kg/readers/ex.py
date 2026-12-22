"""ex.py OUT DB RUN SFX,..|ref: hits of the first gather: (t, member, spell, amount, crit, target entry, target key, killed, pet/kind, hp fraction), casts and own/target auras; second 0 as in common.py"""
from common import *
def ours(db,run,sfx):
    O=load(db,run,sfx); c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
    for s,P in O.items():
        g2={g:m for m,g in P['guid'].items()}; q=','.join(map(str,g2)); H=[];W=[]
        for t,g,f,y,p in c.execute(f"select t,guid,feature,type,payload from event where run_id=? and guid in ({q}) and feature='damage' and type in('done','white','pet_white') and t between ? and ? order by t,id",(run,P['T']-60000,P['T']+100000)):
            d=json.loads(p); m=g2[g]; z=(t-P['T'])/1000
            if y=='done': H.append((z,m,d['spell'],d['amount'],d.get('crit'),d.get('target_entry'),d.get('target_guid'),d.get('killed'),d.get('kind'),d.get('source_entry')))
            else: W.append((z,m,d))
        P['hits']=H; P['white']=W
    return O
def refr():
    from lib import ref
    r=ref('26582959'); R=pickle.load(open('jo/ref.pkl','rb')); T0=R['T']; ACT,ABIL=r.master(); pl=r.players()
    own={a:v.get('petOwner') for a,v in ACT.items() if v.get('petOwner')}
    who={a:('tank' if v['role']=='tank' else 'healer' if v['role']=='healer' else v['spec'].split('-')[1]) for a,v in pl.items()}
    H=[]
    for e in r.events('DamageTaken','Enemies',check=False):
        t=r.fs(e['timestamp'])-T0
        if not -60<t<130 or e['type']!='damage': continue
        s=own.get(e.get('sourceID'),e.get('sourceID')); te=ACT.get(e.get('targetID'),{}).get('gameID')
        if s not in who: continue
        a=e.get('amount',0)+e.get('absorbed',0)
        if a<=0: continue
        H.append((t,who[s],0 if e['abilityGameID']==1 else e['abilityGameID'],a,e.get('hitType')==2,te,(e['targetID'],e.get('targetInstance',0)),bool(e.get('overkill')),'periodic' if e.get('tick') else '',ACT.get(e['sourceID'],{}).get('gameID') if e['sourceID'] in own else 0,e.get('unmitigatedAmount'),(e.get('hitPoints'),e.get('maxHitPoints'))))
    R['hits']=H
    B=[]
    for dt,h in(('Buffs','Friendlies'),('Buffs','Enemies'),('Debuffs','Enemies'),('Debuffs','Friendlies')):
        try:
            for e in r.events(dt,h,check=False):
                t=r.fs(e['timestamp'])-T0
                if -200<t<130: B.append((t,e['type'],who.get(own.get(e.get('sourceID'),e.get('sourceID')),e.get('sourceID')),who.get(e.get('targetID'),(e.get('targetID'),e.get('targetInstance',0))),e.get('abilityGameID'),e.get('stack')))
        except Exception as x: print(dt,h,x)
    R['buffs']=sorted(set(B),key=lambda x:x[0]); print(len(H),len(B)); return R
if sys.argv[2]=='ref': pickle.dump(refr(),open(sys.argv[1],'wb'))
else:
    O=ours(sys.argv[2],int(sys.argv[3]),sys.argv[4].split(',')); pickle.dump(O,open(sys.argv[1],'wb')); print({s:(len(P['hits']),P['T']) for s,P in O.items()})
