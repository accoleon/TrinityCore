import json,collections,statistics as st
S='/home/accoleon/wowmidnight-runtime/evidence/i1903eb/scratch'
SP={71:'Arms',260:'Outlaw',261:'Sub',262:'Ele',264:'RestoSh',70:'Ret',65:'HolyP',103:'Feral',104:'Guardian',268:'Brew',250:'Blood',256:'Disc',577:'Havoc',251:'Frost'}
O=json.load(open(S+'/ref.json')); pools=[]
for o in O:
    ab={int(k):v for k,v in o['ab'].items()}; ci={int(k):v for k,v in o['ci'].items()}
    b=o['bellow'][1]*1000+o['start']
    print('==',o['code'],o['fight'],'bellow2',o['bellow'][1])
    A=collections.defaultdict(lambda:collections.Counter())
    for x in o['hl']:
        if x['type']=='absorbed' and abs(x['timestamp']-b)<400 and x.get('extraAbilityGameID')==1234681: A[x['targetID']][(x['abilityGameID'],ab.get(x['abilityGameID']),x.get('sourceID'))]+=x['amount']
    # pool per barrier application on a target
    ser=collections.defaultdict(list)
    for x in o['hl']:
        if x['type']=='absorbed' and x['abilityGameID']==1307578: ser[x['targetID']].append((x['timestamp'],x['amount']))
    for t,v in ser.items():
        cur=[v[0]]
        for a in v[1:]:
            if a[0]-cur[0][0]>25000: pools.append(sum(z[1] for z in cur)); cur=[]
            cur.append(a)
        pools.append(sum(z[1] for z in cur))
    for x in o['dt']:
        if x.get('abilityGameID')==1234681 and x['type']=='damage' and abs(x['timestamp']-b)<400:
            c=ci.get(x['targetID'],{}); aft=x['amount']+(x.get('absorbed')or 0)
            bf=[(int(q),ab.get(int(q))) for q in (x.get('buffs')or'').split('.') if q]
            print(f" {SP.get(c.get('specID'),c.get('specID')):8} unmit {x['unmitigatedAmount']/1e3:5.0f} after {aft/1e3:5.0f} mit {100*(1-aft/x['unmitigatedAmount']):4.1f}% abs {(x.get('absorbed')or 0)/1e3:4.0f} hp {x.get('hitPoints')}/{x.get('maxHitPoints')} vers {c.get('versatilityDamageReduction')} avoid {c.get('avoidance')} stam {c.get('stamina')} over {x.get('overkill')}")
            print('      abs',[(n,round(v/1e3)) for n,v in A[x['targetID']].most_common()]); print('      buffs',bf)
print('barrier totals',sorted(round(p/1e3) for p in pools))
