# copies the windows round every carry gather of an unpacked archive into a small database: extract.py ARCHIVE_NAME DB OUTDB
import sqlite3, sys, json
name, db, out = sys.argv[1:4]
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True, timeout=60)
cols = [r[1] for r in c.execute("pragma table_info(event)")]
rows = c.execute("select run_id,t,guid,payload from event where subsystem='Group' and feature='pull' and type='carry' and payload like '%\"gather\"%' order by t").fetchall()
if not rows: 
    rows = c.execute("select run_id,t,guid,payload from event where feature='pull' and type='carry' and payload like '%\"gather\"%' order by t").fetchall()
rows=[r for r in rows if json.loads(r[3]).get('result')=='gather']
print(name, 'gathers', len(rows))
if not rows: sys.exit()
names = dict(c.execute("select guid,name from bot"))
o = sqlite3.connect(out)
o.executescript("create table if not exists win(id integer primary key,arch text,run_id int,t int,tank int,party text,payload text);create table if not exists ev(win int,t int,guid int,feature text,type text,x real,y real,z real,payload text);create table if not exists nm(arch text,guid int,name text);")
for run,t,g,p in rows:
    d=json.loads(p)
    if d.get('boss')!=241812: continue
    sfx = names[g][-2:]
    # party members: same map rows that name the same instance are found by name suffix, else by group in run.enter
    mem=[k for k,n in names.items() if n and n[-2:]==sfx]
    if len(mem)>12 or len(mem)<5:
        mem=[r[0] for r in c.execute("select distinct guid from event where run_id=? and t between ? and ? and map=2825 and guid is not null",(run,t-5000,t+5000))]
    w=o.execute("insert into win(arch,run_id,t,tank,party,payload) values(?,?,?,?,?,?)",(name,run,t,g,sfx,p)).lastrowid
    q=",".join(map(str,mem))
    o.executemany("insert into ev values(?,?,?,?,?,?,?,?,?)",((w,)+r for r in c.execute(f"select t,guid,feature,type,x,y,z,payload from event where run_id=? and t between ? and ? and guid in ({q})",(run,t-90000,t+150000))))
    o.executemany("insert into nm values(?,?,?)",[(name,k,names[k]) for k in mem])
    ks=c.execute(f"select t,payload from event where run_id=? and t<? and guid in ({q}) and feature='run' and type in('keystone','keystone_forces') order by t",(run,t)).fetchall()
    o.executemany("insert into ev values(?,?,?,?,?,?,?,?,?)",[(w,a,g,'KEY','key',0,0,0,b) for a,b in ks])
    rp=c.execute(f"select t,feature,type,payload from event where run_id=? and t between ? and ? and guid in ({q}) and (feature='pull' and type in('route_pull','chain','carry','prepull','walk_plan') or feature='wipe' or feature='death')",(run,t-600000,t+900000)).fetchall()
    o.executemany("insert into ev values(?,?,?,?,?,?,?,?,?)",[(w,a,g,'W:'+f,ty,0,0,0,b) for a,f,ty,b in rp])
    en=c.execute("select opened_ms,ended_ms,name,result from encounter where run_id=? and opened_ms between ? and ?",(run,t-5000,t+900000)).fetchall()
    o.executemany("insert into ev values(?,?,?,?,?,?,?,?,?)",[(w,a,g,'ENC',n,0,0,0,json.dumps(dict(end=b,result=r,name=n))) for a,b,n,r in en])
o.commit()
