"""g70 at Nalorakk: damage of each carried creature on the tank and on the others, by ability; deaths of the creatures from last hit taken by the party."""
import glob,json,collections
for f in sorted(glob.glob('/home/accoleon/wowmidnight-runtime/evidence/i1903fe/nal/ref/2[1-5]*.json')):
    d=json.load(open(f)); names={a['id']:a.get('name') for a in d['actors']}; pl={a['id']:a['subType'] for a in d['actors'] if a['type']=='Player'}
    if f.endswith('dummy'): print(d.keys())
    t0=min(e['timestamp'] for e in d['boss'] if e.get('abilityGameID')==1242860 and e['type']=='begincast')-5000
    ab={a['gameID']:a['name'] for a in d.get('abilities',[])}
    sw=collections.Counter(e['targetID'] for e in d['taken'] if e.get('abilityGameID')==1); tank=sw.most_common(1)[0][0]
    src=collections.defaultdict(lambda:[0,0,0,0,1e9,-1e9]); byab=collections.Counter()
    for e in d['taken']:
        if e['targetID'] not in pl or e.get('type')!='damage' and 'amount' not in e: continue
        n=names.get(e.get('sourceID'),'?'); 
        if e.get('sourceID') in pl: continue
        k=n+'.%s'%e.get('sourceInstance',1) if n not in('Nalorakk','Echo of Nalorakk',"Zul'jarra") else n; o=0 if e['targetID']==tank else 2; s=src[k]; t=(e['timestamp']-t0)/1000
        s[o]+=e.get('unmitigatedAmount',0) or 0; s[o+1]+=e.get('amount',0)+e.get('absorbed',0); s[4]=min(s[4],t); s[5]=max(s[5],t)
        if n not in('Nalorakk','Echo of Nalorakk',"Zul'jarra"): byab[(n,ab.get(e['abilityGameID'],e['abilityGameID']),'tank' if o==0 else 'others')]+=e.get('unmitigatedAmount',0) or 0
    print('\n+%s'%d.get('key',d.get('level')),list(d.keys()) if '24' in f else '')
    for k,s in sorted(src.items(),key=lambda x:x[1][4]): 
        if s[0]+s[2]>1e6: print('  %-26s %4.0f..%4.0f tank unmit %.1fM land %.1fM | others unmit %.1fM land %.1fM'%(k,s[4],s[5],s[0]/1e6,s[1]/1e6,s[2]/1e6,s[3]/1e6))
    print('  ',[(k,round(v/1e6,1)) for k,v in byab.most_common(10)])
    print('   deaths',[(round((e['timestamp']-t0)/1000),pl.get(e.get('targetID'))) for e in d['deaths']])
