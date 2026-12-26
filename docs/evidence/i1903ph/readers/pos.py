# pos.py DB RUN INST A B step: members' places and health each step
import sys,sqlite3
a=sys.argv; d=sqlite3.connect(f'file:{a[1]}?mode=ro',uri=True); kr,st=d.execute('select id,started_ms from keystone_run where run_id=? and instance_id=?',a[2:4]).fetchone(); M=dict(d.execute('select guid,spec from keystone_member where keystone_run=?',(kr,)))
A,B,S=map(float,a[4:7]); ids=sorted(M,key=lambda g:M[g]!=268 and M[g]!=250); sc=None
print('        ',' '.join('%-20s'%M[g] for g in ids))
t=A
while t<B:
    o=[]
    for g in ids:
        r=d.execute('select x,y,hp,max_hp from member_sample where guid=? and t between ? and ? order by t limit 1',(g,st+t*1000,st+(t+S)*1000)).fetchone()
        o.append('%-20s'%('(%.0f,%.0f) %d%%'%(r[0]/100,r[1]/100,100*r[2]/r[3]) if r else '-'))
    print('%7.1f '%t,' '.join(o)); t+=S
