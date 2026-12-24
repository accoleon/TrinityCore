# per key: samples of the tank and of any member nearer to an avoided standing spawn than its keep_yd, out of the reach of a corpse; closest approach of the tank to the Strikers
import sqlite3,re,math,sys
A="/home/accoleon/wowmidnight/stacks/active/i1903ca/tree/sql/updates/characters/bots/bots_2_data_bot_dungeon_corridor.sql"
av={int(a):float(b) for a,b in re.findall(r"\(2825, 1, (\d{8}), ([\d.]+)\)",open(A).read())}
pos={}
for l in open('spawn.tsv'):
    g,x,y,m=l.split()
    if int(g) in av and m=='0': pos[int(g)]=(float(x),float(y))
db,run=sys.argv[1],int(sys.argv[2]); c=sqlite3.connect(f"file:{db}?mode=ro",uri=True)
for kid,inst,t0 in c.execute("select id,instance_id,started_ms from keystone_run where run_id=?",(run,)).fetchall():
    dead={}
    for s,x,y in c.execute("select begin_ms,begin_x,begin_y from creature_combat where run_id=? and instance_id=? and begin_ms<?",(run,inst,t0+420000)):
        for g,(a,b) in pos.items():
            if math.hypot(a-x,b-y)<9: dead[g]=min(s,dead.get(g,1<<60))
    r=[]
    for g,n,role in c.execute("select guid,name,role from keystone_member where keystone_run=?",(kid,)).fetchall():
        near={};mn=999
        for t,x,y in c.execute("select t,x,y from member_sample where run_id=? and guid=? and t between ? and ?",(run,g,t0,t0+420000)):
            x/=100;y/=100
            for s,(a,b) in pos.items():
                if t>=dead.get(s,1<<60): continue
                d=math.hypot(a-x,b-y)
                if s in(11000579,11000580,11000585): mn=min(mn,d)
                if d<av[s]: near[s]=min(near.get(s,99),round(d))
        r.append((n[:5],f"striker {mn:.0f}",{k-11000000 if k<12000000 else k:v for k,v in near.items()} if role.lower().startswith('tank') else len(near)))
    print(n[-2:],r)
