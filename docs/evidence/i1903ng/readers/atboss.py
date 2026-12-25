import sqlite3,subprocess,sys,time
E="/home/accoleon/wowmidnight/stacks/active/i1903ng/logs/worldserver/bots-events.sqlite"
S=set("aj ak al am an ao ap aq ar".split()); t0=time.time()*1000-5000; done={}
end=time.time()+900
while time.time()<end and len(done)<9:
    c=sqlite3.connect(f"file:{E}?mode=ro",uri=True)
    rows=c.execute("select k.id,k.started_ms,m.name from keystone_run k join keystone_member m on m.keystone_run=k.id where k.started_ms>? and m.role like 'tank%'",(t0,)).fetchall()
    c.close()
    for k,ms,n in rows:
        if n[-2:] in S and k not in done and time.time()*1000-ms>2000:
            r=subprocess.run(["/home/accoleon/wowmidnight/tools/observe/observe","i1903ng","console",f"bots atboss {n} 3207"],capture_output=True,text=True)
            done[k]=n; print(k,n,round((time.time()*1000-ms)/1000,1),r.stdout.strip()[-300:],r.stderr.strip()[-200:],flush=True)
    time.sleep(1)
print("done",len(done))
