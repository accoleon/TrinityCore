"""place.py SLICE DB LOG MAXSEC PARTIES: puts each party's Shaman and healer on the north edge of the deck 0.9 s before a Poison Spear Volley 1246986 begins there (the places
at which i1903xo's and i1903xf's member was refused every step; the healer's first place is the crack through which i1903xt's Paladin fell), and ends when PARTIES parties have the pack dead or after MAXSEC. A cast that begins in under 0.3 s is let go."""
import json,sqlite3,subprocess,sys,threading,time
sl,db,log,maxs,want=sys.argv[1],sys.argv[2],sys.argv[3],float(sys.argv[4]),int(sys.argv[5])
PLACES={'Mogrun':['4881.71 -4851.62 -54.96','4876.00 -4852.00 -54.50'],'Mabred':['4868.43 -4849.22 -54.14','4867.33 -4852.82 -53.93']}
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True,timeout=20); t0=time.time(); run=c.execute('select max(run_id) from run').fetchone()[0]
last=c.execute('select coalesce(max(id),0) from event_row').fetchone()[0]; due=[]; n={}; out=open(log,'a',buffering=1)
def send(batch):
    lines='\n'.join(f'bots teleport {b} {p} 2825' for b,p in batch); at=time.time()
    r=subprocess.run(['/home/accoleon/wowmidnight/tools/observe/observe',sl,'console',lines],capture_output=True,text=True)
    for b,p in batch: out.write(json.dumps({'t':int(at*1000),'done':int(time.time()*1000),'bot':b,'place':p,'rc':r.returncode})+'\n')
while time.time()-t0<maxs:
    names={}
    for party,name in c.execute('select k.party,m.name from keystone_run k join keystone_member m on m.keystone_run=k.id where k.run_id=?',(run,)):
        names.setdefault(int(party.split('-')[-1],16),[]).append(name)
    for i,t,p in c.execute("select id,t,payload from event_row where id>? and feature='timeline' and type='entry' order by id",(last,)).fetchall():
        last=max(last,i); d=json.loads(p)
        if d.get('spell')==1246986 and d.get('state')=='added': due.append((t/1000+d['due_ms']/1000,d['party']))
    now=time.time(); go=[(a,p) for a,p in due if a-now<=2.2]; due=[x for x in due if x not in go]; batch=[]
    for a,p in go:
        if a-now<0.3: continue
        for b in names.get(p,[]):
            for k,v in PLACES.items():
                if b.startswith(k): n[b]=n.get(b,-1)+1; batch.append((b,v[n[b]%2]))
    if batch: threading.Thread(target=send,args=(batch,)).start()
    dead=c.execute("select count(*) from (select instance_id from creature_combat cc join unit u on u.id=cc.unit where cc.run_id=? and u.entry=245146 and cc.begin_x>4800 and cc.killer is not null group by 1 having count(distinct cc.unit)>=2)",(run,)).fetchone()[0]
    if dead>=want: break
    time.sleep(0.15)
time.sleep(3); print(f'ended after {time.time()-t0:.0f} s, parties with both Warbringers dead: {dead}')
