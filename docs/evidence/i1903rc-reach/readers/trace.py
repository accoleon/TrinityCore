"""One member and its healer over a window of a key: positions second by second, then every movement event of the two.
usage: trace.py DB KEY FROM TO SPEC"""
import sqlite3,sys,json,math
p,k,a,b,spec=sys.argv[1],int(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4]),int(sys.argv[5])
d=sqlite3.connect(f'file:{p}?mode=ro',uri=True)
rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
i,st,rt=d.execute('select instance_id,started_ms,route from keystone_run where id=?',(k,)).fetchone()
M={g:(s,n) for g,s,n in d.execute('select guid,spec,name from keystone_member where keystone_run=?',(k,))}
HE=(257,256,264,65,105,270,1468); TK=(250,268,104,73,66,581)
h=next(g for g in M if M[g][0] in HE); t=next(g for g in M if M[g][0] in TK); m=next(g for g in M if M[g][0]==spec)
S={}
for T,g,x,y,hp,mx,fl,sp in d.execute('select t,guid,x,y,hp,max_hp,flags,spell from member_sample where run_id=? and instance_id=? and t between ? and ?',(rn,i,st+a*1000,st+b*1000)):
    if g in M: S.setdefault(round((T-st)/1000,1),{})[g]=(x/100,y/100,100*hp/max(1,mx),fl,sp)
print(p,k,rt,{M[g] for g in M})
last=-9
for s in sorted(S):
    q=S[s]
    if s-last<.9 or m not in q or h not in q: continue
    last=s; f=lambda g:'%.0f,%.0f %3.0f%%'%q[g][:3] if g in q else '-'
    print('%7.1f M %s sp%s | H %s sp%s | T %s | MH %.0f MT %.0f HT %.0f'%(s,f(m),q[m][4],f(h),q[h][4],f(t),math.dist(q[m][:2],q[h][:2]),math.dist(q[m][:2],q[t][:2]) if t in q else -1,math.dist(q[h][:2],q[t][:2]) if t in q else -1))
skip={'aura','learn_cast','defensive_forecast','projection','window','idle_gap','cooldown_plan','deadly','followup','defensive_hold'}
for T,g,sub,fe,ty,by,x,y,pl in d.execute("select t,guid,subsystem,feature,type,by,x,y,payload from event_row where run_id=? and t between ? and ? and guid in(?,?) order by t",(rn,st+a*1000,st+b*1000,m,h)):
    if ty in skip or sub in('Items','Debug','Guide','Quest') : continue
    if sub=='Combat' and fe in('timeline','facing','metrics','cooldown'): continue
    print('%8.2f %s %s.%s.%s %s %s'%((T-st)/1000,'M' if g==m else 'H',sub,fe,ty,'%.0f,%.0f'%(x or 0,y or 0),pl[:330]))
