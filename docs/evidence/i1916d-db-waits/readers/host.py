"""host.py RECORDING FROM TO : the host recording's pressure (percent of the second) and dirty pages between two clock times of 2026-12-26."""
import json,sys,datetime
T=lambda s:datetime.datetime.strptime('2026-12-26 '+s,'%Y-%m-%d %H:%M:%S').timestamp()
a,b=T(sys.argv[2]),T(sys.argv[3]); p=None
print('time      processor  i/o some  i/o full  memory full  dirty MB')
for l in open(sys.argv[1]):
    if not l.startswith('{"t": '): continue
    t=float(l[6:l.index(',')])
    if t<a-2 or t>b: continue
    r=json.loads(l)
    if p:
        dt=(r['t']-p['t'])*1e4; P=lambda k,m:(r['host'][k][m]-p['host'][k][m])/dt
        print(datetime.datetime.fromtimestamp(r['t']).strftime('%T'),'%10d %9d %9d %12d %9d'%(P('cpu','some'),P('io','some'),P('io','full'),P('memory','full'),r['dirty']['Dirty:']/1024))
    p=r
