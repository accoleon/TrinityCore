"""rides.py: every ride of the tank in both sets: walked by waypoints or by a chase (gather leg), how it ended, the seconds stood, and what the ride was to save."""
import sys; sys.path.insert(0,'/tmp/qw/x/r'); import mj
for d in('qr','qf'):
  for P in mj.load(f'/tmp/qw/{d}/p'):
    tk=[g for g in P['mem'] if P['mem'][g]=='Blood'][0]; wp=None; lost=0
    for e in P['ev']:
        if e[1]!=tk: continue
        if e[2]=='pull' and e[3]=='walk_plan' and e[4].get('result')=='planned': wp=e[4].get('gather')
        if e[2]=='pace' and e[3]=='ride' and e[4]['case'] in('pull','guide'):
            x=e[4]; s=x['result']=='stands'; lost+=(x['seconds']+x['saves_s'])*s
            print(d,P['s'],P['lv'],round(e[0]-x['seconds'],1),x['result'],'gather' if wp else 'open','plan_yd',round(x['plan_yd']),'rode_yd',round(x['rode_yd']),'seconds',round(x['seconds'],1),'saves_s',round(x['saves_s'],1))
    print(d,P['s'],P['lv'],'stood plus unsaved',round(lost,1),'s')
