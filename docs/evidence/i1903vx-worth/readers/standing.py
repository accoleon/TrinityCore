import sqlite3,sys,json
"""standing.py FILE INSTANCE TARGET SECOND: the auras that stand on the healer and on the target, and the healer's lines, around an order that was not pressed."""
f,i,n,s=sys.argv[1],int(sys.argv[2]),sys.argv[3],float(sys.argv[4]); c=sqlite3.connect(f)
q,z=c.execute('select id,started_ms from keystone_run where instance_id=?',(i,)).fetchone(); g=c.execute('select guid from keystone_member where name=?',(n,)).fetchone()[0]; h=c.execute("select guid from keystone_member where keystone_run=? and role='healer'",(q,)).fetchone()[0]; t=z+s*1000
def st(w):
    a={}
    for sp,wh,tt,du in c.execute('select spell,what,t,duration_ms from member_aura where guid=? and t<=? and t>? order by t',(w,t+500,t-60000)): 
        if wh==2: a.pop(sp,None)
        else: a[sp]=(round((tt-t)/1000,1),du)
    return a
H,M=st(h),st(g); print(f,i,n,s,'\n healer alone',{k:v for k,v in H.items() if k not in M},'\n member alone',{k:v for k,v in M.items() if k not in H})
for tt,ty,p in c.execute("select t,feature||'/'||type,payload from event_row where guid=? and t between ? and ? order by t",(h,t-300,t+1800)): print('   ',round((tt-t)/1000,2),ty,p[:260])
