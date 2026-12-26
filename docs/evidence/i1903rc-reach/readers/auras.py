"""The auras on one member over a window of a key, with who cast them. usage: auras.py DB KEY FROM TO SPEC"""
import sqlite3,sys
p,k,a,b,spec=sys.argv[1],int(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4]),int(sys.argv[5])
d=sqlite3.connect(f'file:{p}?mode=ro',uri=True); rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
i,st=d.execute('select instance_id,started_ms from keystone_run where id=?',(k,)).fetchone()
g=d.execute('select guid from keystone_member where keystone_run=? and spec=?',(k,spec)).fetchone()[0]
for r in d.execute('select (a.t-?)/1000.0,a.spell,a.what,a.stacks,a.duration_ms,u.name from member_aura a left join unit u on u.id=a.caster where a.run_id=? and a.guid=? and a.t between ? and ? order by a.t',(st,rn,g,st+a*1000,st+b*1000)): print('%.2f'%r[0],*r[1:])
print('hits')
for r in d.execute('select (a.t-?)/1000.0,a.spell,a.damage,a.absorbed,a.hp,a.max_hp,a.killed,u.name from damage_taken a left join unit u on u.id=a.source where a.run_id=? and a.guid=? and a.t between ? and ? order by a.t',(st,rn,g,st+a*1000,st+b*1000)): print('%.2f'%r[0],*r[1:])
