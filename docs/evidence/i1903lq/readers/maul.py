"""Every Echoing Maul 1242887 on a member: hit, absorbs, health before, own/other defensives cast in the 12 s before. usage: maul.py DB RUN LETTERS"""
import sys, json, collections as C, statistics as S
sys.path.insert(0, "/home/accoleon/wowmidnight/stacks/active/i1903lq/tree/docs/evidence/i1903kq/readers")
from ours import load
D={498:'DP',642:'DShield',6940:'Sac',1022:'BoP',204018:'Spellward',108271:'Astral',31224:'Cloak',5277:'Evasion',1966:'Feint',118038:'DbtS',386208:'DefStance',23920:'Reflect',190456:'IP',31821:'AuraM',48707:'AMS',51052:'AMZ',97462:'Rally',108270:'Bulwark',198103:'EarthEl',185311:'Vial',22812:'Bark',61336:'SI',5487:'Bear',98008:'SLT',108280:'HTT',207399:'APT',432459:'Armament',1307578:'Soulcoil',974:'ES',462854:'Sky'}
N={65:'Holy',71:'Arms',262:'Ele',261:'Sub',250:'Blood',268:'Brew',264:'Resto',103:'Feral',260:'Outlaw'}
al=C.defaultdict(list)
for p in load(sys.argv[1],int(sys.argv[2]),"Nalorakk",("Combat.damage","Combat.death","Combat.rotation","Combat.heal","Combat.timeline")):
    if p['tag'] not in sys.argv[3].split(',') : continue
    casts=[(e[0],e[1],e[6].get('spell'),e[6].get('target') or e[6].get('target_name')) for e in p['ev'] if e[2]=='Combat.rotation' and e[3]=='cast_verified' and e[6].get('spell') in D]
    print('==',p['tag'],p['result'],round(p['len']))
    for t,g,k,ty,x,y,d in p['ev']:
        if k!='Combat.damage' or ty!='taken' or d.get('spell')!=1242887: continue
        mx=d['max_hp']; own=[(round(u-t,1),D[s]) for u,gg,s,tt in casts if gg==g and -20<=u-t<=0]
        oth=[(round(u-t,1),N[p['who'][gg][2]],D[s],tt) for u,gg,s,tt in casts if gg!=g and -12<=u-t<=0 and s in(6940,1022,204018,31821,51052,97462,98008,108280)]
        print(' %5.1f %-6s %s bef %3.0f%% of %.2fM hit %.2fM orig %.2fM abs %.2fM ok %.2f'%(t,N[p['who'][g][2]],'DEAD' if d['killed'] else 'ok  ',100*(d['hp']+d['damage'])/mx if not d['killed'] else 100*(d['health_removed'])/mx,mx/1e6,d['damage']/1e6,d['original']/1e6,(d['absorbed'] or 0)/1e6,(d.get('overkill')or 0)/1e6),own,oth,d.get('absorbs'))
