import sys,collections as C
sys.path.insert(0,'/tmp/qw/x/r'); import mj
c=C.Counter()
for S in('qr','qf'):
  for P in mj.load(f'/tmp/qw/{S}/p'):
    for e in P['ev']:
        if e[2]=='shelter' and e[3]=='phase' and e[4].get('result')=='seek':
            c[(S,e[4]['phase'],round(e[4]['lead_ms']/1000),round(e[4]['ms_until_wind']/1000))]+=1
for k,v in sorted(c.items()): print(k,v)
