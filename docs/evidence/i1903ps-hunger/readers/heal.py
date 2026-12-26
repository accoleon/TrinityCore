import sqlite3,re,collections as C
nm={}
def show(tag,B,S,T,D):
    print(tag); print('   eff heal M/10s',[round(B[x]/1e6,2) for x in range(90,200,10)],'sum100-170',round(sum(B[x] for x in range(100,170,10))/1e6,1)); print('   taken M/10s  ',[round(T[x]/1e6,2) for x in range(90,200,10)])
    print('   healer casts',dict(S.most_common(14)))
    print('   dives on (yds)',D)
B=C.Counter();S=C.Counter();T=C.Counter();sp=C.Counter()
for l in open('/tmp/ps_log.txt'):
    f=l.rstrip('\n').split('|')
    t=float(f[0]);b=int(t//10)*10
    m=re.search(r' amount=(\d+)',f[7]); a=int(m[1]) if m else 0
    if f[1]=='HealiF' and f[2]=='heal' and 'pet' not in f[6]: B[b]+=a; sp[(f[3],f[4])]+=a if 100<=t<170 else 0
    if f[1]=='HealiF' and f[2]=='absorbed': B[b]+=a; sp[(f[3],f[4])]+=a if 100<=t<170 else 0
    if f[1]=='DamagF': T[b]+=a+int((re.search(r' absorbed=(\d+)',f[7]) or [0,0])[1])
    if f[1]=='CastsF' and f[2]=='cast' and f[3]=='Restor' and 100<=t<170: S[f[4]]+=1
show('LOG',B,S,T,''); print('   by spell',[(k[0][:6],k[1],round(v/1e6,2)) for k,v in sp.most_common(22)])
import subprocess
def name(i):
    if i not in nm:
        o=subprocess.run(['/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2','get','SpellName','--id',str(i)],capture_output=True,text=True).stdout; m=re.search(r'Name\s+(.+)',o); nm[i]=m[1].strip() if m else str(i)
    return nm[i]
N={264:'Restor',62:'Arcane',261:'Subtle',104:'Guardi',71:'Arms'}
import json
for db,k in (('oy',11),('pd',9),('pd',4),('pd',6),('pd',10)):
    d=sqlite3.connect(f'file:/home/accoleon/.claude-personal/jobs/dfafac33/tmp/{db}.sqlite?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
    rn,i,st=d.execute('select run_id,instance_id,started_ms from keystone_run where id=?',(k,)).fetchone()
    M={g:N[s] for g,s in d.execute('select guid,spec from keystone_member where keystone_run=?',(k,))}; q=','.join(map(str,M))
    B=C.Counter();S=C.Counter();T=C.Counter();sp=C.Counter()
    for t,g,s,e,a in d.execute(f'select t,guid,spell,effective,absorbed from heal_done where run_id=? and guid in({q}) and t between ? and ?',(rn,st+90000,st+199999)):
        x=(t-st)/1000; B[int(x//10)*10]+=e or 0; 
        if 100<=x<170: sp[(M[g],s)]+=e or 0
    for t,h,a in d.execute(f'select t,health_removed,absorbed from damage_taken where run_id=? and guid in({q}) and t between ? and ?',(rn,st+90000,st+199999)): T[int((t-st)//10000)*10]+=(h or 0)+(a or 0)
    for t,g,ty,p in d.execute("select t,guid,type,payload from event_row where run_id=? and instance_id=? and type in('cast_verified','cast_unverified') and t between ? and ?",(rn,i,st+100000,st+170000)):
        if M.get(g)=='Restor': S[name(json.loads(p)['spell'])]+=1
    show(f'{db} {k}',B,S,T,''); print('   by spell',[(a[:6],name(b),round(v/1e6,2)) for (a,b),v in sp.most_common(22)])
