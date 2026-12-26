import sqlite3, subprocess, threading, time
P="/home/accoleon/wowmidnight/stacks/active/i1903uo/logs/worldserver/bots-events.sqlite"
def st(g):
    db=sqlite3.connect("file:%s?mode=ro"%P,uri=True,timeout=20); r=db.execute("select flags from member_sample where guid=? order by t desc limit 1",(g,)).fetchone(); db.close(); return r[0] if r else 0
def kill(n):
    o=subprocess.run(["tools/observe/observe","i1903uo","console","bots kill "+n],capture_output=True,text=True,cwd="/home/accoleon/wowmidnight").stdout.strip()[-60:]; print(int(time.time()*1000),n,o,flush=True)
def go(s):
    db=sqlite3.connect("file:%s?mode=ro"%P,uri=True,timeout=20)
    g=db.execute("select guid from keystone_member where name=?",("Mogrun"+s,)).fetchone()[0]; end=time.time()+100
    while time.time()<end and not (st(g)&1 and st(g)&4): time.sleep(.4)
    kill("Mogrun"+s); time.sleep(1)
    while time.time()<end and not st(g)&1: time.sleep(.4)
    if st(g)&1: kill("Mogrun"+s)
ts=[threading.Thread(target=go,args=(s,)) for s in ("pd","pe","pf","pg")]
[t.start() for t in ts]; [t.join() for t in ts]
