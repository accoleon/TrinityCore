"""quake_tick.py RAW.pkl...: every event of Earthquake's ground 1247367 on a logged player: its amount, whether immune, seconds after its last gain of the aura and after the youngest strike 1247366 of the last 30 s whose place lies within 9 yd."""
import pickle,sys,math
for f in sys.argv[1:]:
    raw=pickle.load(open(f,'rb')); s=lambda e:(e['timestamp']-raw['zero'])/1000
    land=[(s(e),e['x']/100,e['y']/100) for e in raw['T']['DamageTaken','Friendlies'] if e['abilityGameID']==1247366 and 'x' in e]
    au=[(s(e),e['targetID']) for e in raw['T']['Debuffs','Friendlies'] if e.get('abilityGameID')==1247367 and e['type']=='applydebuff']
    for e in raw['T']['DamageTaken','Friendlies']:
        if e['abilityGameID']!=1247367: continue
        t=s(e); g=[t-a for a,b in au if b==e['targetID'] and a<=t+.02]; x,y=e.get('x',0)/100,e.get('y',0)/100
        l=[(round(t-a,2),round(math.dist((x,y),(p,q)),1)) for a,p,q in land if 0<=t-a<=31 and math.dist((x,y),(p,q))<=9]
        print(f[-12:-4],round(t,1),raw['pl'][e['targetID']]['spec'],'amount',(e.get('amount') or 0)+(e.get('absorbed') or 0),'hitType',e.get('hitType'),'tick',e.get('tick'),'after gain',round(min(g),2) if g else None,'circles (s since, yd)',l)
