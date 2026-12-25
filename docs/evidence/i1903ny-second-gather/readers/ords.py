from base import *
c=open_db(sys.argv[1]); run=int(sys.argv[2])
NM={121471:'Blades',185313:'Dance',107574:'Avatar',167105:'Smash',227847:'Bladestorm',365350:'Surge',265187:'Tyrant',1261193:'Boomstick',426591:'Goremaw',280719:'SecTec',114051:'Asc',0:'TRK/POT'}
for n,i,s,rt,M in keys(c,run):
    if rt[4:] not in ROUTES: continue
    G=gathered(c,run,M); t=G[1] if len(G)>1 else s+150000; out=C.defaultdict(list)
    for x,g,p in c.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and type='order' and payload like '%%\"kind\":\"burst\"%%' and t between ? and ? order by t",(run,i,t-60000,t+30000)):
        j=json.loads(p)
        if j['action']!='spell' or j['spell'] not in(121471,107574,365350,265187): continue
        if j['state'] in('accepted',): continue
        out[NM[j['spell']]].append('w%d %+.1f %s%s%s'%(j['window'],(x-t)/1000,j['state'],'('+j['reason']+')' if j['reason'] else '',' held '+j['held'] if j['held'] else ''))
    w=[('w%d %s %+.1f %s %d/%d'%(j['window'],j['result'],(x-t)/1000,j['pack'],j['at_tank'],j['most'])) for x,j in ((x,json.loads(p)) for x,p in c.execute("select t,payload from event_row where run_id=? and instance_id=? and type='burst_window' and t between ? and ? order by t",(run,i,t-40000,t+30000)))]
    print(rt[4:],n,'|',' ; '.join(w)); 
    for k,v in out.items(): print('     ',k,', '.join(v))
