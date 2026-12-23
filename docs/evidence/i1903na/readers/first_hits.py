"""first_hits.py CACHE CODE FIGHT: from the cached Warcraft Logs answers of one fight, each creature's first friendly event (damage or debuff): how many are
opened by which spell, and for the spells that choose their own targets how many of their hits are a creature's first event while nothing of its fight ran."""
import gzip,json,os,sys,collections as C
d,code,fight=sys.argv[1:4]; ev={}
for f in os.listdir(d):
    if not f.endswith('.gz'): continue
    s=gzip.open(f'{d}/{f}','rt').read()
    if code not in s[:400] or 'events(' not in s[:400]: continue
    j=json.loads(s); rep=((j.get('data') or {}).get('reportData') or {}).get('report') or {}
    for k,v in rep.items():
        if isinstance(v,dict) and isinstance(v.get('data'),list):
            for e in v['data']:
                if e.get('fight') in(None,int(fight)): ev[(e.get('timestamp'),e.get('type'),e.get('sourceID'),e.get('sourceInstance'),e.get('targetID'),e.get('targetInstance'),e.get('abilityGameID'))]=e
E=sorted(ev.values(),key=lambda e:e['timestamp']); print('events',len(E),C.Counter(e['type'] for e in E).most_common(8))
players={e['sourceID'] for e in E if e['type']=='cast' and e.get('abilityGameID') in(1259101,)}  # refined below
AREA={1310209:'Void Eruption',1310088:'Acidbrood Scourge',1306639:'Venomfang Burst',1286970:'Rune of Unleashed Fire',1287663:'Lingering',77478:'Earthquake',188443:'Chain Lightning',447425:'Earthquake',459497:'Nimble Flurry',285466:'Lava Burst overload',188389:'Flame Shock',46968:'Shockwave',845:'Cleave',50842:'Blood Boil',1259101:'?'}
src={e['sourceID'] for e in E if e.get('abilityGameID') in(1310209,1310088)}
print('sources',src)
first={}; t0=E[0]['timestamp']
hits=C.Counter()
for e in E:
    if e['type']=='damage' and e.get('sourceID') in src and e.get('targetID') not in src:
        k=(e['targetID'],e.get('targetInstance') or 1); hits[e['abilityGameID']]+=1
        first.setdefault(k,e)
    
c=C.Counter(e['abilityGameID'] for e in first.values()); print('creatures',len(first)); print([(a,AREA.get(a,''),n,hits[a]) for a,n in c.most_common(30)])
seen=sorted(first.values(),key=lambda e:e['timestamp'])
for e in seen:
    if e['abilityGameID'] in AREA and AREA[e['abilityGameID']] in('Void Eruption','Acidbrood Scourge','Venomfang Burst','Rune of Unleashed Fire'):
        # was any enemy action by it before, and other creatures first hit within 6 s before
        k=(e['targetID'],e.get('targetInstance') or 1)
        act=[x['timestamp'] for x in E if x.get('sourceID')==k[0] and (x.get('sourceInstance') or 1)==k[1] and x['timestamp']<=e['timestamp']]
        near=[x for x in seen if 0<=e['timestamp']-x['timestamp']<=8000 and x is not e]
        print(round((e['timestamp']-t0)/1000,1),AREA[e['abilityGameID']],'target',k,'acted before',bool(act) and round((act[-1]-e['timestamp'])/1000,1),'others opened within 8 s before',len(near))
if len(sys.argv)>4:
    for t in sys.argv[4:]:
        print('==',t)
        for e in E:
            if abs((e['timestamp']-t0)/1000-float(t))<1.2 and e['type'] in('damage','applydebuff','summon') : print(round((e['timestamp']-t0)/1000,2),e['type'],e.get('sourceID'),'->',e.get('targetID'),e.get('targetInstance'),e.get('abilityGameID'),(e.get('x'),e.get('y')),e.get('amount'))
