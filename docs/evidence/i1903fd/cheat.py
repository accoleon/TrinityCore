from norm import *
o=json.load(open(f'{S}ref-{REFS[0][0]}.json')); T=o['tank'][0]; t0=o['meta']['startTime']; N={int(k):v[0] for k,v in o['ab'].items()}
print({k:len(v) for k,v in o.items() if isinstance(v,(list,dict))})
for k in('dt','hl','cs','bf'):
    for e in o[k]:
        t=(e['timestamp']-t0)/1000
        if 57.9<=t<=60.5 and e.get('targetID')==T and not(k=='hl' and N.get(e['abilityGameID']) in('Vital Flame','Celestial Fortune')):
            print(round(t,2),k,e['type'],e['abilityGameID'],N.get(e['abilityGameID']),e.get('sourceID')==T,{x:e.get(x) for x in('amount','overkill','absorbed','hitPoints','maxHitPoints','extraAbilityGameID') if e.get(x) is not None})
