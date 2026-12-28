from q import *
for k in sys.argv[1].split(','):
    i,t0=K[k]
    for t,p in c.execute("select t,payload from event_row where type='kill_first_kept_off' and json_extract(payload,'$.instance_id')=? and payload like '%272074%' order by t",(i,)):
        d=json.loads(p); print(k,round((t-t0)/1000,1),d['member_name'][:7],'#%s'%d['guid'],d['why'])
