import sys; sys.path.insert(0,'/tmp/gy'); from rl import *
for x,nm in(('24309606','Sentinel of Winter'),('24309606','Ruthless Totemcaller')):
    r,act,ab,pl,tk,df,de,ca,ce,h,own,t0=load(x)
    ev=sorted(df+de+ce,key=lambda e:e['timestamp'])
    f=next(e for e in ev if act.get(e.get('targetID'),{}).get('name')==nm and 'Acid' in str(ab.get(e['abilityGameID'])))
    t=f['timestamp'];print('==',nm,r.fs(t))
    for e in sorted(ev+ca,key=lambda e:e['timestamp']):
        if t-9000<e['timestamp']<t+2500:
            a=act.get(e.get('sourceID'),{}).get('name');b=act.get(e.get('targetID'),{}).get('name')
            if nm in(a,b) or (e['type']=='cast' and own(e.get('sourceID')) in pl and any(w in str(ab.get(e['abilityGameID'])) for w in('Totem','Charge','Projection','Keg','Hurl','Shock'))): print(' %.2f %s %s %s%s->%s%s'%((e['timestamp']-t)/1000,e['type'],ab.get(e['abilityGameID']),a,e.get('sourceInstance',''),b,e.get('targetInstance','')))
# the rain between fights: 26582959, 27596246, 27700909: gaps. For each Surging Totem cast: seconds in which Acid Rain hits, time to next gather's first creature
for x in('26582959','27596246','27700909'):
    r,act,ab,pl,tk,df,de,ca,ce,h,own,t0=load(x)
    sh=[p for p,i in pl.items() if 'Shaman-Restoration' in i['spec']][0]
    first={}
    for e in sorted(df+de+ce,key=lambda e:e['timestamp']):
        for s in('source','target'):
            k=(e.get(s+'ID'),e.get(s+'Instance') or 1)
            if own(k[0]) in pl or not act.get(k[0],{}).get('gameID'): continue
            first.setdefault(k,r.fs(e['timestamp']))
    ac=[r.fs(e['timestamp']) for e in de if 'Acid Rain' in str(ab.get(e['abilityGameID']))]
    C1=sorted((r.fs(e['timestamp']),ab.get(e['abilityGameID'])) for e in ca if e['sourceID']==sh and e['type']=='cast' and e['abilityGameID'] in(444995,108287,1221348))
    F=sorted(first.values())
    print(x);print(' '.join('%s%.0f'%('S' if n=='Surging Totem' else 'P',t) for t,n in C1 if t<420));
    print(' new creatures at',' '.join('%d'%t for t in F if t<420))
    # Acid hits within 24 s after last S and creatures newly fighting within that rain: how many hits land on a creature within 3 s of its first event
