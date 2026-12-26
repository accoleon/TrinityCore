from base import *
n0=int(sys.argv[2]); who=sys.argv[3]; lo,hi=float(sys.argv[4]),float(sys.argv[5])
for n,(inst,st,m) in enumerate(K,1):
    if n!=n0: continue
    g=m[who]; nm=d.execute('select name from bot where guid=?',(g,)).fetchone()[0]
    for t,f,p in d.execute("select t,subsystem||'.'||feature||'.'||type,payload from event_row where run_id=? and t between ? and ? and (guid=? or (instance_id=? and payload like ?)) order by t",(rn,st+lo*1000,st+hi*1000,g,inst,'%'+nm+'%')):
        print('%.1f'%((t-st)/1e3),f,p[:int(sys.argv[6]) if len(sys.argv)>6 else 260].replace('"group":"Party-0-','"g":"'))
