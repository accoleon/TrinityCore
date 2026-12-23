"""upt.py: uptime of an aura while a boss is fought, both sides from their own aura rows: log = applied to removed in the boss windows; ours = encounter_aura of the party's member."""
import pickle,sqlite3,collections as C,statistics as st
S={432496:'Holy Bulwark',432502:'Sacred Weapon',414193:'Awakening',1287770:'Versatile Warrior',374585:'Rune Mastery',461130:'Visceral Strength',1229746:'Arcanoweave Insight',434255:'Blessing of the Forge',31884:'Avenging Wrath',55233:'Vampiric Blood',77535:'Blood Shield',195181:'Bone Shield',273947:'Hemostasis',433925:'Essence of the Blood Queen',391459:'Sanguine Ground',81256:'Dancing Rune Weapon',48792:'Icebound',434153:"Gift of the San'layn",1244893:'Beacon of the Savior',1245369:'Savior absorb',81141:'Crimson Scourge'}
L=pickle.load(open('log.pkl','rb')); sp=L['sp']; A=L['A']; W=[]
for n in (241812,244100,246404):
    t=[e['t'] for e in L['DamageDone'] if A.get(e.get('targetID'),{}).get('gameID')==n]; W.append((min(t),max(t)))
print('log boss windows',W)
def up(s,who,win):
    r=[];a=None
    for e in L['Buffs']:
        if e['abilityGameID']==s and e['targetID']==who:
            if e['type']=='applybuff' and a is None: a=e['t']
            elif e['type']=='removebuff' and a is not None: r.append((a,e['t'])); a=None
            elif e['type']=='removebuff' and not r: r.append((-99,e['t']))
    if a is not None: r.append((a,1e9))
    return sum(max(0,min(b,y)-max(a,x)) for a,b in r for x,y in win)/sum(y-x for x,y in win)
O=C.defaultdict(list); names={'Kedr':'Blood','Brae':'Holy'}
for d in ('mj','nb'):
    c=sqlite3.connect(f'file:{d}/e.sqlite?mode=ro',uri=True)
    enc={i:(z-a) for i,a,z in c.execute("select id,opened_ms,ended_ms from encounter where map=2825 and ended_ms-opened_ms>60000")}
    pl={(e,g):n[:4] for e,g,n in c.execute('select encounter,guid,name from encounter_player')}
    au=C.Counter()
    for e,g,s,u in c.execute('select encounter,guid,spell,uptime_ms from encounter_aura'): 
        if e in enc and s in S: au[e,g,s]+=u
    for (e,g),n in pl.items():
        if e in enc and n in names:
            for s in S: O[names[n],s,d].append(au[e,g,s]/enc[e])
tot=[(min(e['t'] for e in L['DamageDone']),max(e['t'] for e in L['DamageDone']))]
for w,i in (('Blood',1),('Holy',8)):
    for s,n in S.items(): 
        f=lambda d:(lambda v:f"{st.mean(v)*100:5.0f} (n {len(v)})")(O[w,s,d]) if O[w,s,d] else '-'
        print(f"{w:6}{s:8} {n:28} log bosses {up(s,i,W)*100:4.0f} whole {up(s,i,tot)*100:4.0f} | ours bosses mj {f('mj')} nb {f('nb')}")
