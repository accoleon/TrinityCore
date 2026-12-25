# the Check lines the standing readers do not print, from one archive: healer waits, damage in seconds 40 to 50, Keg Smash and Breath of Fire 15 to 100, gaps in the stand,
# Fortifying Brew, and the paladin's effective healing beside the health the party lost. args: sqlite
import sys; sys.path.insert(0,'/tmp/ob')
from d import *; from sum import casts
import statistics as st
rows=[]
for k in keys():
    R={k['M'][x][2]:x for x in k['M']}; t=R['tank']; h=R['healer']; ids=','.join(map(str,k['M']))
    died=min([e[0] for e in ev(k,['death','died'],0,200,t)] or [200])
    E=ev(k,['chain'],5,140,t); stand=[e[0] for e in E if e[5].get('result')=='stand'][0]
    w=0;o=None;hp=[]
    for e in E:
        if e[5].get('result')=='healer_wait': o=e[0]; hp.append(round(e[5].get('tank_hp_pct') or 0))
        if e[5].get('result')=='healer_wait_end' and o: w+=e[0]-o; o=None
    dmg=c.execute("select sum(amount) from damage_done where run_id=? and instance_id=? and guid in(%s) and t between ? and ?"%ids,(k['run'],k['inst'],k['s']+40000,k['s']+50000)).fetchone()[0]/1e6
    x=casts(k,t,15,100); ks=[a for a,s in x if s==121253]; bof=[a for a,s in x if s==115181]
    kk=[a for a,s in casts(k,t,stand,min(died,125)) if s==121253]; gap=max([b-a for a,b in zip(kk,kk[1:])] or [0])
    heal=c.execute("select sum(effective+coalesce(absorbed,0)*0) from heal_done where run_id=? and instance_id=? and guid=? and t between ? and ?",(k['run'],k['inst'],h,k['s']+20000,k['s']+80000)).fetchone()[0]/1e6
    lost=c.execute("select sum(health_removed) from damage_taken where run_id=? and instance_id=? and guid in(%s) and t between ? and ?"%ids,(k['run'],k['inst'],k['s']+20000,k['s']+80000)).fetchone()[0]/1e6
    fort=[(round(a,1),) for a,s in casts(k,t,15,130) if s==115203]
    rows.append((stand,w,dmg,len(ks),len(bof),gap,heal,lost,heal/lost))
    print(k['name'],'stand %.1f healer_wait %.1f s at tank health %s | damage 40-50 %.1fM | KS %d BoF %d longest gap in the stand %.1f | paladin heals 20-80 %.1fM, party lost %.1fM, ratio %.2f | tank dies %s'%(stand,w,hp,dmg,len(ks),len(bof),gap,heal,lost,heal/lost,round(died,1) if died<200 else '-'))
print('median stand %.1f wait %.1f damage %.1f KS %.1f BoF %.1f gap %.1f heal %.1f lost %.1f ratio %.2f'%tuple(st.median(x) for x in zip(*rows)))
