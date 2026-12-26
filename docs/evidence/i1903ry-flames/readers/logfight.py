#!/usr/bin/env python3
"""logfight.py OUTDIR FILE.pkl...: every cast of the five players in the fight with Loa Speaker Nanea beside each half second's strikes of Volatile Flames,
Earthquake and Searing Magma, one file a log; to stdout the strikes and the casts that lower, absorb, or answer damage."""
import pickle,sys,os,collections as C
SP={1309931:'Flames',1247366:'Quake',1247367:'Patch',1246825:'Magma'}
DEF=dict((k,v) for k,v in __import__('json').load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'defs.json'))).items())
out=sys.argv[1]
for f in sys.argv[2:]:
    d=pickle.load(open(f,'rb')); T=d['T']; act=d['act']; pl=d['pl']; ab=d['ab']; fs=lambda e:(e['timestamp']-d['zero'])/1000
    nm=lambda i:(ab.get(i) or {}).get('name') if isinstance(ab.get(i),dict) else ab.get(i) or str(i)
    gid=lambda i:(act.get(i) or {}).get('gameID')
    na=[fs(e) for e in T['DamageDone','Friendlies'] if gid(e.get('targetID'))==244889]; a,b=min(na),max(na)
    sh=lambda i:pl[i]['spec'].split('-')[1][:5]
    H=C.defaultdict(list); hp={}
    ev=[]
    for e in T['DamageTaken','Friendlies']:
        t=fs(e)
        if a-1<=t<=b+1 and e.get('targetID') in pl and e.get('abilityGameID') in SP and (e.get('maxHitPoints') or 0)>1000:
            m=e['maxHitPoints']; H[round(t*2)/2,SP[e['abilityGameID']]].append((sh(e['targetID']),100*((e.get('amount') or 0)+(e.get('absorbed') or 0))/m,100*(e.get('unmitigatedAmount') or 0)/m,100*(e.get('hitPoints') or 0)/m))
    for (t,s),v in H.items():
        w=C.defaultdict(lambda:[0,0,0,100])
        for n,p,u,h in v: w[n][0]+=1; w[n][1]+=p; w[n][2]+=u; w[n][3]=min(w[n][3],h)
        ev.append((t-a,0,s+' '+' '.join(f'{n}:{x[1]:.0f}%/{x[2]:.0f}>{x[3]:.0f}' for n,x in w.items())))
    for e in T['Casts','Enemies']:
        t=fs(e)
        if a-1<=t<=b+1 and e['type'] in('cast','begincast'): ev.append((t-a,1,f"ENEMY {e['type']} {gid(e['sourceID'])} {nm(e['abilityGameID'])} {e['abilityGameID']}"))
    keys=C.Counter()
    for e in T['Casts','Friendlies']:
        t=fs(e)
        if a-4<=t<=b+1 and e.get('sourceID') in pl and e['type']=='cast' and not e.get('fake'):
            i=e['abilityGameID']; m=e.get('maxHitPoints') or 0; h=100*(e.get('hitPoints') or 0)/m if m else -1
            to=e.get('targetID'); to=' at '+sh(to) if to in pl and to!=e['sourceID'] else ''
            k=str(i) in DEF; ev.append((t-a,2 if k else 3,f"{sh(e['sourceID'])} {nm(i)} {i}{to} hp {h:.0f}"))
    ev.sort()
    r=os.path.basename(f)[4:-4]
    with open(f'{out}/fight-{r}.txt','w') as o:
        print(f'{r}: her fight {b-a:.0f} s; seconds from the first damage on her; strikes: member:taken%/before reductions>health after',file=o)
        for t,k,s in ev: print(f'{t:6.1f} {s}',file=o)
    print('==',r,f'{b-a:.0f} s')
    for t,k,s in ev:
        if k==2 or (k==0 and not s.startswith('Magma')) or (k==1 and 'Totem' in s): print(f'{t:6.1f}',s)
