import sys,math
from lg import load
for run in map(int,sys.argv[1].split(',')):
    o=load(run); ab=o['ab']; n=lambda x:(ab.get(x,{}).get('name') if isinstance(ab.get(x),dict) else ab.get(x)); w=[i for i,p in o['pl'].items() if p['spec']=='Warrior-Arms']
    sq=[e['s'] for e in o['ev']['Casts','Enemies'] if e['abilityGameID']==1235623 and e['type']=='begincast']
    print('##',run,'squall casts',[round(x) for x in sq],'touches',[(round(e['s']),o['pl'][e['targetID']]['spec'],e.get('amount',0)+e.get('absorbed',0)) for e in o['ev']['DamageTaken','Friendlies'] if e['abilityGameID'] in(1235641,1235640) and e['targetID'] in o['pl']])
    for c in sq:
        for i in w:
            print(' cast',round(c)); 
            print('   ',' '.join('%+.1f %s(%.0f,%.0f)'%(e['s']-c,n(e['abilityGameID']),e['y']/100,-e['x']/100) for e in o['ev']['Casts','Friendlies'] if e['sourceID']==i and e['type']=='cast' and c-1<e['s']<c+16 and 'x' in e and not e.get('fake')))
