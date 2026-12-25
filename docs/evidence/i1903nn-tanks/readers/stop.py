from split import *
import sqlite3
cache=M.WclCache(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
r=M.resolve_ref("24460440",cache); r=r[0] if isinstance(r,tuple) else r; R=refside("24460440"); N=R['names']; a=stack0(R['hits'])
CC=('Leg Sweep','Shadowfury','Ring of Peace','Supernova','Dragon\'s Breath','Blinding Light','Hammer of Justice','Mortal Coil','Howl of Terror','Paralysis','Kidney Shot','Blind','Frost Nova','Ring of Frost','Mass Polymorph','Cheap Shot','Clash','Gift of the Naaru','War Stomp','Haymaker','Blast Wave','Axe Toss','Fear','Smoke Bomb','Cloak of Shadows','Feint','Mass Barrier','Darkness','Aura Mastery','Blessing of Protection','Blessing of Sacrifice','Shroud of Concealment','Stoneform','Arcane Torrent','Gravity Lapse','Demonic Gateway','Summon Infernal','Tiger\'s Lust','Vanish','Tricks of the Trade','Exploding Keg')
def ev(o,N): 
    a=stack0(o['hits']); return [(round(c[0]-a),o['members'][c[1]].split('-')[1][:6],nm(c[2],N)) for c in o['casts'] if -5<=c[0]-a<75 and nm(c[2],N) in CC]
print('log',ev(R,N))
try:
    D=[(round(r.fs(e['timestamp'])-a,1),nm(e['abilityGameID'],N)) for e in r.events("Debuffs","Enemies",a+36,a+52) if e['type']=='applydebuff']
    print('log debuffs put on 5 or more enemies at 36-52 s:',Counter(x[1] for x in D).most_common(30)); 
    for k in CC:
        t=[x[0] for x in D if x[1]==k]; 
        if t: print('   ',k,t[:20])
except Exception as e: print('debuffs',str(e)[:200])
for o in pickle.load(open("/tmp/nn/w/nn.pk","rb")):
    if "Monk-Brewmaster" in o['members'].values(): print('ours',o['label'],ev(o,{}))
m=next(g for g,s in R['members'].items() if s=="Monk-Brewmaster")
print('log all casts of the party, 38-46:',[(round(c[0]-a,1),R['members'][c[1]].split('-')[1][:6],nm(c[2],N)) for c in R['casts'] if 38<=c[0]-a<46])
print('log swings on the monk, attacker count per second 38-52:',[sum(1 for e in r.events("DamageTaken","Friendlies",a+t,a+t+1) if e.get('targetID')==m and nm(e['abilityGameID'],N)=='Melee') for t in range(38,52)])
