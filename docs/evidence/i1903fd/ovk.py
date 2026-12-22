from norm import *
for c,n in REFS:
    o=json.load(open(f'{S}ref-{c}.json')); T=o['tank'][0]; t0=o['meta']['startTime']
    print(n,'killing hits on the tank',[(round((e['timestamp']-t0)/1000),e['overkill']) for e in o['dt'] if e.get('targetID')==T and (e.get('overkill') or 0)>0], 'lowest logged health',sorted((round(e['hitPoints']/e['maxHitPoints'],3),round((e['timestamp']-t0)/1000)) for e in o['dt'] if e.get('targetID')==T and e.get('maxHitPoints'))[:3], 'keys',[k for k in o if 'd' in k])
for c,n,at in((REFS[0][0],'ref',58),(REFS[1][0],'second',767)):
    o=json.load(open(f'{S}ref-{c}.json')); T=o['tank'][0]; t0=o['meta']['startTime']; N={int(k):v[0] for k,v in o['ab'].items()}
    L=[]
    for k in('dt','hl','cs','bf'):
        for e in o[k]:
            t=(e['timestamp']-t0)/1000
            if at-1.2<=t<=at+4 and (e.get('targetID')==T or e.get('sourceID')==T) and (k!='bf' or e['type'] in('applybuff','removebuff','applydebuff')) and (k!='hl' or e['type']=='heal'): L.append((round(t,2),k,e['type'],N.get(e.get('abilityGameID')),e.get('amount'),e.get('overkill'),e.get('hitPoints')))
    L.sort(key=lambda x:x[0]); i=next((i for i,x in enumerate(L) if x[5]),0)
    print(n); [print('  ',x) for x in L[max(0,i-12):i+45]]
