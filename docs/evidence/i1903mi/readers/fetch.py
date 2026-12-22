"""fetch.py OUT SPEC CODE FIGHT: one player's events of a logged run into SQLite, no names kept."""
import sys,json,sqlite3
sys.path.insert(0,'/home/accoleon/wowmidnight/tools/lib')
import wcl
out,spec,code,fight=sys.argv[1],sys.argv[2],sys.argv[3],int(sys.argv[4])
w=wcl.GuardedWcl('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')
f=w.query('{reportData{report(code:"%s"){fights(fightIDs:[%d]){startTime endTime keystoneLevel} playerDetails(fightIDs:[%d]) masterData{actors{id gameID type}}}}}'%(code,fight,fight))['reportData']['report']
s,e=f['fights'][0]['startTime'],f['fights'][0]['endTime']
pd=f['playerDetails']['data']['playerDetails']
who=[p['id'] for k in pd.values() for p in k if any((x if isinstance(x,str) else x['spec'])==spec for x in p['specs']) and p['type']=='Druid'][0]
db=sqlite3.connect(out);db.execute('drop table if exists ev');db.execute('create table ev(t,side,type,ab,src,tgt,amount,js)')
db.execute('drop table if exists npc');db.execute('create table npc(id,entry,type)');db.executemany('insert into npc values(?,?,?)',[(a['id'],a['gameID'],a['type']) for a in f['masterData']['actors']])
for side,arg,dts in(('source','sourceID',['Casts','DamageDone','Healing','Resources']),('target','targetID',['DamageTaken','Buffs'])):
    for dt in dts:
        t=s
        while t is not None:
            r=w.query('{reportData{report(code:"%s"){events(fightIDs:[%d],dataType:%s,%s:%d,startTime:%s,endTime:%s,limit:10000,includeResources:true){data nextPageTimestamp}}}}'%(code,fight,dt,arg,who,t,e))['reportData']['report']['events']
            db.executemany('insert into ev values(?,?,?,?,?,?,?,?)',[(x['timestamp']-s,side+':'+dt,x['type'],x.get('abilityGameID'),x.get('sourceID'),x.get('targetID'),x.get('amount'),json.dumps(x)) for x in r['data']])
            t=r['nextPageTimestamp']
db.commit();print(code,fight,'+%s'%f['fights'][0]['keystoneLevel'],round((e-s)/1000),'s',db.execute('select count(*) from ev').fetchone(),w.points_line())
