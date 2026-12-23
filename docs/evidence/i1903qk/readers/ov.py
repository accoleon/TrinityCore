from pulls import *
import sys
keep=('result','why','boss','entry','creatures','proj_kill_s','chance','tank_chance','added_chance','beside','beside_yd','health','health_pct','death_s','tank_hp_pct','lowest_hp_pct','seconds','held_by','summoner','spike','healer_mana_pct','far_yd','stand_ms')
print(__import__('time').strftime('%H:%M'))
want=sys.argv[1]; a=float(sys.argv[2]); full=len(sys.argv)>3
for s,r,db,e,pl in load():
    if e[2]!=want: continue
    nm={g:n for g,n,_,_ in pl}; t0=e[3]
    ks=1798011705530 if s=='qf' else db.execute("select min(t) from event where run_id=? and map=2825",(r,)).fetchone()[0]
    print(f'== {s} i{e[1]} {(t0-ks)/1000:.0f}s {e[5]} {(e[4]-t0)/1000:.0f}s')
    for t,g,ty,p in db.execute("select t,guid,type,payload from event where run_id=? and subsystem='Group' and feature='pull' and type in('leftover','carry','chain') and t between ? and ? order by t",(r,t0-a*1000,t0+1500)):
        d=json.loads(p)
        if g not in nm: continue
        if ty=='chain' and d['result'] not in('stand','goes_on','collapsed','collapse_bound','collapse_begin','begin'): continue
        if ty=='carry' and d['result'] not in('fits','refused','stand','stand_none','gather'): continue
        print(f"  {(t-t0)/1000:6.1f} {ty} "+' '.join(f"{k}={round(d[k],2) if isinstance(d[k],float) else d[k]}" for k in keep if k in d)[:300])
