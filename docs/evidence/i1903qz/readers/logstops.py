"""Every interruptible cast of the stored +20 logs: begun, how it ended, by whom, from where. Writes logstops.pkl."""
from lib import *
import pickle,glob,os
CTRL={"Leg Sweep","Shockwave","Storm Bolt","Blinding Light","Hammer of Justice","Gorefiend's Grasp","Death Grip","Asphyxiate","Capacitor Totem","Thunderstorm","Dragon's Breath","Shadowfury","Kidney Shot","Cheap Shot","Blind","Gouge","Ring of Peace","Paralysis","Blinding Sleet","Bladestorm","Intimidating Shout","War Stomp","Avenger's Shield","Mighty Bash","Incapacitating Roar","Typhoon","Ursol's Vortex","Axe Toss","Mortal Coil","Supernova","Blast Wave","Sundering","Abomination Limb","Polymorph","Hex","Lightning Lasso"}
rows=[]
for f in sorted(glob.glob(W+'docs/reference/mplus/den-of-nalorakk/*.json')):
    L=os.path.basename(f)[:-5]
    if json.load(open(f)).get('mythic_level')!=20: continue
    try:
        r=mc.resolve_ref(L,cache); pl=r.players(); act,ab=r.master()
        ec=[e for e in r.events('Casts','Enemies',check=False) if e['type'] in('begincast','cast')]; ints=list(r.events('Interrupts','Friendlies',check=False)); P=r.positions()
        fc=list(r.events('Casts','Friendlies',check=False)); dt=list(r.events('DamageTaken','Friendlies',check=False))
        try: dd_=list(r.events('Deaths','Enemies',check=False))
        except Exception: dd_=[]
    except BaseException as x:
        print('skip',L,repr(x)[:90]); continue
    if not ec: print('skip',L,'no casts'); continue
    nm=lambda a:(lambda v:v.get('name') if isinstance(v,dict) else v)(ab.get(a)) or str(a)
    entry=lambda i:(act.get(i) or {}).get('gameID') or (act.get(i) or {}).get('game_id')
    tk=[g for g,p in pl.items() if p['role']=='tank'][0]
    def at(k,t,tol=4):
        p=P.get(k) or []; i=bisect.bisect_left(p,[t]); c=[x for x in p[max(0,i-1):i+1] if abs(x[0]-t)<=tol]
        return min(c,key=lambda x:abs(x[0]-t)) if c else None
    di=lambda a,b:round(math.hypot(a[1]-b[1],a[2]-b[2]),1) if a and b else None
    by=C.defaultdict(list)
    for e in ec: by[(e['sourceID'],e.get('sourceInstance',0))].append(e)
    iv=C.defaultdict(list)
    for e in ints: iv[(e.get('targetID'),e.get('targetInstance',0))].append(e)
    died={(e.get('targetID'),e.get('targetInstance',0)):e['timestamp'] for e in dd_}
    hits=C.defaultdict(list)
    for e in dt: hits[(e.get('sourceID'),e.get('sourceInstance',0),e['abilityGameID'])].append(e)
    if not rows: print('fields',ec[0],ints[0],list(P)[:12],list(act.items())[:2])
    for k,es in by.items():
        es.sort(key=lambda e:e['timestamp'])
        for i,e in enumerate(es):
            if e['type']!='begincast': continue
            t=e['timestamp']; a=e['abilityGameID']
            nxt=next((x for x in es[i+1:] if x['type']=='begincast' or x['abilityGameID']==a),None)
            stop=next((x for x in iv[k] if x.get('extraAbilityGameID')==a and t<=x['timestamp']<=t+12000 and (not nxt or x['timestamp']<=nxt['timestamp']+50)),None)
            done=nxt is not None and nxt['type']=='cast' and nxt['abilityGameID']==a and nxt['timestamp']-t<12000
            key=f'{k[0]}.{k[1]}'; s=r.fs(t); c0=at(key,s)
            row=dict(log=L,t=round(s,1),entry=entry(k[0]),unit=k,spell=a,name=nm(a),tank=di(c0,at(f'{tk}.0',s)),near=min((x for x in(di(c0,at(f'{g}.0',s)) for g in pl) if x is not None),default=None),mem=sorted(x for x in(di(c0,at(f'{g}.0',s)) for g in pl) if x is not None))
            if stop:
                g=stop['sourceID']; s2=r.fs(stop['timestamp'])
                row.update(end='interrupt',by=(pl.get(g) or {}).get('spec') or 'pet:'+str((act.get(g) or {}).get('name')),with_=nm(stop['abilityGameID']),after=round(s2-s,2),d0=di(c0,at(f'{g}.0',s)),d1=di(at(key,s2),at(f'{g}.0',s2)))
            elif done:
                h=[x for x in hits[(k[0],k[1],a)] if nxt['timestamp']-50<=x['timestamp']<=nxt['timestamp']+4000]
                sh=[((x.get('amount',0) or 0)+(x.get('absorbed',0) or 0))/x['maxHitPoints'] for x in h if x.get('maxHitPoints')]
                row.update(end='completed',after=round((nxt['timestamp']-t)/1000,2),share=[round(x,2) for x in sh],kill=sum(1 for x in h if x.get('overkill')))
            else:
                dead=died.get(k); row.update(end='died' if dead and dead<=t+4000 else 'other',after=None)
                # control pressed at that place shortly before the next cast could have ended
                c=[x for x in fc if x['type']=='cast' and x['sourceID'] in pl and t<=x['timestamp']<=t+4000 and nm(x['abilityGameID']) in CTRL]
                row['ctrl']=[(pl[x['sourceID']]['spec'].split('-')[-1],nm(x['abilityGameID']),round((x['timestamp']-t)/1000,1)) for x in c]
            rows.append(row)
    print('ok',L,len(rows))
pickle.dump(rows,open('/tmp/logstops.pkl','wb'))
