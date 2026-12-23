"""nopack.py: every stretch of `not_asked: no_pack` over 5 s: what the party struck in it, and the pull rows of the 3 s before it"""
import sys,collections as C
sys.path.insert(0,'/tmp/qw/x/r'); import mj
for S in('qr','qf'):
  for P in mj.load(f'/tmp/qw/{S}/p'):
    ev=P['ev']; L=[(e[0],e[4].get('result'),e[4].get('why')) for e in ev if e[2]=='pull' and e[3]=='leftover']
    for x,y in zip(L,L[1:]):
        if x[2]=='no_pack' and y[0]-x[0]>4:
            d=C.Counter()
            for e in ev:
                if e[2]=='damage' and e[3]=='done' and x[0]<=e[0]<=y[0]: d[e[4].get('target')]+=e[4]['amount']/1e6
            if sum(d.values())<2: continue
            print(S,P['s'],round(x[0]),round(y[0]-x[0]),'s',{k:round(v,1) for k,v in d.most_common(3)},'then',y[1:])
            for e in ev:
                if x[0]-2.5<=e[0]<=x[0]+.1 and e[2] in('pull','run') and e[3] not in('chain','leftover_x') : print('      ',round(e[0]-x[0],1),e[3],{k:e[4][k] for k in('result','why','reason','route_pull','creatures','name','alive','what') if k in e[4]})
