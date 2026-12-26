from base import *
from track import key as tr
rows=[]
for n,(inst,st,m) in enumerate(K,1):
    s=(d.execute("select t from event_row where run_id=? and instance_id=? and type='burst_window' and payload like '%\"stood\"%' order by t",(rn,inst)).fetchone()[0]-st)/1e3
    o=[]; beg=None; sec=[]; hill=False
    for t,ty,p in d.execute("select t,type,payload from event_row where run_id=? and instance_id=? and feature='pull' and type in('secure','chain','approach') and t between ? and ? order by t",(rn,inst,st+7000,st+s*1000+50)):
        j=json.loads(p); T=(t-st)/1e3
        if ty=='chain' and j['result']=='target': o.append('%d@%.1f'%(j['order'],T))
        if ty=='chain' and j['result']=='draw': o.append('d%d@%.1f'%(j['leg'],T))
        if ty=='chain' and j['result'] in('regroup','defer','joined','member_wait','stop'): 
            if j['result']!='member_wait': o.append('%s@%.1f'%(j['result'],T))
        if ty=='approach' and j['when']!='plan' and j['leg']==4 and '(43' in j.get('waypoints','') : hill|=any(float(w.split(',')[2].rstrip(')'))>108 for w in j['waypoints'].split())
        if ty=='secure' and j['result']!='begin' and j['seconds']>.3: o.append('SEC%.1f(leg%d)@%.1f'%(j['seconds'],j['leg'],T))
    print(n,'stood %.1f'%s,'HILL' if hill else '    ',' '.join(o))
