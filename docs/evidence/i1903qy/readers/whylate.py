"""whylate.py: between the first blow of route pull 21 and of 23/24: what the next pull was refused for, seconds each reason stood"""
import sys,collections as C
sys.path.insert(0,'/tmp/qw/x/r'); import mj,keys
for S in('qr','qf'):
  for P in mj.load(f'/tmp/qw/{S}/p'):
    if P['lv']!=20: continue
    o=keys.build(P); pl=o['pulls']; f=lambda r: min(x[0] for x in pl[r]) if pl.get(r) else 1e9
    a,b=f(21),min(f(22),f(23),f(24)); w=C.Counter(); last=None; g=[]
    for e in P['ev']:
        if e[2]!='pull' or not a-1<=e[0]<=b+1: continue
        d=e[4]
        if e[3]=='leftover':
            if last: w[last[1]]+=e[0]-last[0]
            last=(e[0],(d.get('result'),d.get('why')))
        if e[3] in('chain','jail') and d.get('result') not in('target',): g.append((round(e[0]-a),d.get('result'),d.get('why') or d.get('reason') or ''))
    if last: w[last[1]]+=b-last[0]
    print(S,P['s'],f"{b-a:.0f}s",{str(k):round(v) for k,v in w.most_common(6)},'\n     ',g[:22])
