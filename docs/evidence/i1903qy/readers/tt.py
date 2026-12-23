import sys,collections as C
sys.path.insert(0,'/tmp/qw/x/r'); import mj
src=open('/tmp/qy/exits.py').read()
for S in('qr','qf'):
  for P in mj.load(f'/tmp/qw/{S}/p'):
    ev=P['ev'];mem=P['mem'];W=[]
    for e in ev:
        x=e[4]
        if e[2]=='shelter' and 'ms_until_calm' in x and x.get('phase') in('warning','wind'):
            b=e[0]+x['ms_until_calm']/1000
            if not W or b>W[-1]+16: W.append(b)
    for b in W:
        r=C.defaultdict(list)
        for e in ev:
            if e[1] in mem and e[2]=='damage' and e[3]=='taken' and e[4].get('spell')==1252825 and b-13<e[0]<b+2: r[mem[e[1]][:4]].append(round(e[0]-b+11.2,1))
        if r: print(S,P['s'],round(b-11.2),dict(r))
