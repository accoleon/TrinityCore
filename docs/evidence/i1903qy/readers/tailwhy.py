"""tailwhy.py: what kept the next pull away while the party struck the last one or two creatures of the snow field"""
import sys,collections as C
sys.path.insert(0,'/tmp/qw/x/r'); import mj
for S,k,a,b in(('qr','aa',859,935),('qr','ab',754,779),('qr','ac',710,754),('qr','ad',750,801),('qf','aa',716,737),('qf','ac',843,945),('qf','ad',716,736)):
    P=next(iter(mj.load(f'/tmp/qw/{S}/p',[k]))); w=C.Counter(); last=(a,'?')
    for e in P['ev']:
        if e[2]=='pull' and e[3]=='leftover' and e[0]<=b:
            r=f"{e[4].get('result')}:{e[4].get('why') or ''}"
            if e[0]>a: w[last[1]]+=e[0]-max(a,last[0])
            last=(e[0],r)
    w[last[1]]+=b-max(a,last[0]); print(S,k,a,b,{x:round(y) for x,y in w.most_common(8)})
