# compare.py BASE_DIR CAND_DIR : the timers per 60 s window beside the keys' clocks, and the play of both sets
import sys,sqlite3,subprocess,os,statistics as st,random,json
W='/home/accoleon/wowmidnight-runtime/i1916b-work/'
def db(d,n):
    o=W+n+'.sqlite'
    if not os.path.exists(o): subprocess.run(['zstd','-dqf',d+'/bots-events.sqlite.zst','-o',o],check=True)
    return sqlite3.connect('file:%s?mode=ro'%o,uri=True)
def q(c,s,*a): return c.execute(s,a).fetchall()
out={}
for n,d in (('base',sys.argv[1]),('candidate',sys.argv[2])):
    c=db(d,n); run=q(c,'select max(run_id) from run')[0][0]
    ks=q(c,"select party,min(t),instance_id from (select json_extract(payload,'$.party') party,t,instance_id,payload from event_row where run_id=? and feature='run' and type='keystone' and payload like '%running%') group by instance_id",run)
    starts={i:t for p,t,i in ks if i}
    out[n]=(c,run,starts)
    print(n,'keys',len(starts),'start spread s',round((max(starts.values())-min(starts.values()))/1000,1))
    t0=min(starts.values())
    rows={}
    for l in open(d+'/perf.txt'):
        f=l.split(); k=dict(x.split('=') for x in f[3:] if '=' in x); rows.setdefault(int(f[0]),{})[f[2]]=k
    for t in sorted(rows):
        r=rows[t]; b=r['ai_update']; per=lambda k:int(r[k].get('cpu_us',0))/60/70/1000 if k in r else 0
        print(' window end, key second %4d  ticks %6s  ms of processor time per bot and second:'%(t-t0/1000,r['world_tick']['calls']),' '.join('%s %.2f'%(k,per(k)) for k in ('ai_update','ai_instance_party','rotation_update_bot','rotation_dsl','rotation_cast_issue','dungeon_update_bot','hazard_scan')),'| cores%% cooldown_plan %.1f map_dungeon %.0f log %.1f; calls ai %s scans %s'%(int(r['cooldown_plan'].get('cpu_us',0))/6e5 if 'cooldown_plan' in r else 0,int(r['map_update_dungeon']['cpu_us'])/6e5,int(r['event_log_write']['cpu_us'])/6e5,b['calls'],r.get('hazard_scan',{}).get('calls')))
def perkey(n,sql):
    c,run,starts=out[n]; return [ (q(c,sql.format(run=run,i=i,a=t,b=t+250000))[0][0] or 0) for i,t in starts.items()]
def perm(a,b,N=4000):
    d=abs(st.mean(a)-st.mean(b)); x=a+b; h=0; random.seed(1)
    for _ in range(N): random.shuffle(x); h+=abs(st.mean(x[:len(a)])-st.mean(x[len(a):]))>=d-1e-12
    return h/N
w="run_id={run} and instance_id={i} and t between {a} and {b}"
for name,sql in (('damage done, millions',"select sum(amount)/1e6 from damage_done where "+w),
  ('casts',"select count(*) from event_row where feature='rotation' and type='cast_verified' and "+w),
  ('hazard avoid rows',"select count(*) from event_row where feature='avoid' and type='hazard' and "+w),
  ('damage taken, millions',"select sum(health_removed)/1e6 from damage_taken where "+w),
  ('Rotten Ground hits',"select count(*) from damage_taken where spell=1297701 and "+w),
  ('ms left at a step out',"select avg(json_extract(payload,'$.cast_left_ms')) from event_row where feature='avoid' and type='hazard' and payload like '%\"what\":\"ground\"%' and json_extract(payload,'$.cast_left_ms')>0 and "+w),
  ('interrupts cast',"select count(*) from event_row where feature='rotation' and type='interrupt' and "+w),
  ('interrupts landed',"select count(*) from event_row where type='interrupt_outcome' and payload like '%interrupted%' and "+w),
  ('second gather cleared, s',"select (min(t)-{a})/1e3 from event_row where feature='pull' and type='pull' and json_extract(payload,'$.result')='cleared' and json_extract(payload,'$.pull_n')>=2 and "+w),
  ('deaths',"select count(*) from event_row where feature='death' and type='died' and "+w)):
    try:
        a,b=perkey('base',sql),perkey('candidate',sql); print('%-26s base %.2f candidate %.2f  p %.3f'%(name,st.mean(a),st.mean(b),perm(a,b)))
    except Exception as e: print(name,e)
sp={}
for n in out:
    c,run,starts=out[n]; cls=dict(q(c,'select guid,class from bot'))
    for i,t in starts.items():
        for g,k in q(c,"select guid,count(*) from event_row where feature='rotation' and type='cast_verified' and run_id=? and instance_id=? and t between ? and ? group by 1",run,i,t,t+250000): sp.setdefault(cls.get(g),{}).setdefault(n,[]).append(k/(250/60))
        for g,k in q(c,"select guid,sum(amount) from damage_done where run_id=? and instance_id=? and t between ? and ? group by 1",run,i,t,t+250000): sp.setdefault(cls.get(g),{}).setdefault(n+' dps',[]).append(k/250/1e3)
for k,v in sorted(sp.items(),key=str):
    if len(v)==4: print('class %s casts a minute %.1f -> %.1f p %.3f; thousand damage a second %.1f -> %.1f p %.3f'%(k,st.mean(v['base']),st.mean(v['candidate']),perm(v['base'],v['candidate']),st.mean(v['base dps']),st.mean(v['candidate dps']),perm(v['base dps'],v['candidate dps'])))
