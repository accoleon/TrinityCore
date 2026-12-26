from lib import *
ids={1297778:'Arc Lightning',1247030:'Poison Spear Volley',1246957:'Primal Echo',1246687:'Lightning Bolt'}
for L in LOGS+('24460440','27677950'):
    r=mc.resolve_ref(L,cache); pl=r.players(); act,ab=r.master(); print('=====',L)
    sp={g:p['spec'].split('-')[-1] for g,p in pl.items()}
    ec=[e for e in r.events('Casts','Enemies',check=False)]
    al={k:(v.get('name') if isinstance(v,dict) else v) for k,v in ab.items()}
    rel=[k for k,v in al.items() if v in('Arc Lightning','Poison Spear Volley','Primal Echo','Poison Spear')]
    for a in rel:
        x=[e for e in ec if e['abilityGameID']==a]
        print(a,al[a],'casts',dict(C.Counter(e['type'] for e in x)),'targets',C.Counter(sp.get(e.get('targetID'),'-') for e in x if e['type']=='cast').most_common(5))
        h=[e for e in r.events('DamageTaken','Friendlies',check=False) if e['abilityGameID']==a and e.get('targetID') in pl]
        print('    hits',len(h),C.Counter(sp[e['targetID']] for e in h).most_common(6),'net k',sorted(round((e.get('amount',0) or 0)/1e3) for e in h)[-8:],'gross',sorted(round(((e.get('amount',0) or 0)+(e.get('absorbed',0) or 0))/1e3) for e in h)[-8:],'unmit',sorted(round((e.get('unmitigatedAmount',0) or 0)/1e3) for e in h)[-5:])
        if a in(1297778,1247030) or 'Arc' in al[a]:
            print('    at',[(round(r.fs(e['timestamp'])),e['type'][:5],sp.get(e.get('targetID'))) for e in x][:16],'| hits',[(round(r.fs(e['timestamp']),1),sp[e['targetID']],round(((e.get('amount',0) or 0)+(e.get('absorbed',0) or 0))/1e3)) for e in h][:12])
print('OURS')
for p in OURS:
  for d,rn,i,st,en,m in keys(p):
    sp={g:s_ for g,s_,_,_ in m}
    for a in(1297778,1247030):
        h=d.execute('select t,guid,health_removed,absorbed,hp,max_hp,killed from damage_taken where run_id=? and instance_id=? and spell=? and t>=? order by t',(rn,i,a,st)).fetchall()
        print(p,i,ids[a],[(round((t-st)/1000,1),sp.get(g),round(((x or 0)+(y or 0))/1e3),round(100*h_/mh),'DEAD' if k else '') for t,g,x,y,h_,mh,k in h])
