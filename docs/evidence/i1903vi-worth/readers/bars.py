import sqlite3,json,sys,collections as C,statistics as S,bisect
c=sqlite3.connect(sys.argv[1]); H=C.defaultdict(list); role=dict(c.execute('select guid,role from keystone_member'))
for t,g,p in c.execute('select t,guid,100.0*(health_removed+absorbed+blocked)/max_hp from damage_taken where max_hp>0 order by t'): H[g].append((t,p or 0))
R=C.defaultdict(list)
for t,g,p in c.execute("select t,guid,payload from event_row where type='defensive_worth'"):
    j=json.loads(p)
    if role.get(g)=='tank' or 'usual_pct' not in j or j['deadly'] or j['endangered']: continue
    v=H[g]; a=bisect.bisect_left(v,(t,)); L=0
    while a<len(v) and v[a][0]<t+8000: L+=v[a][1]; a+=1
    k='no track' if j['usual_pct']<0 else 'share' if j['bar_pct']>=.69*j['usual_pct']-1 and j['bar_pct']<.72*j['usual_pct'] else 'full' if abs(j['bar_pct']-j['usual_pct'])<2 else 'below'
    R[k].append((j['loss_pct'],j['bar_pct'],j['usual_pct'],j['fight_left_s'],j['next_ms']/1000,j['rest_pct'],L))
for k,v in R.items(): print(k,len(v),'loss bar usual left next rest landed8',[round(S.median(x[i] for x in v)) for i in range(7)],'mean landed',round(S.mean(x[6] for x in v)))
