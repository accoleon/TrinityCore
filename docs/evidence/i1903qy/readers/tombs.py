import sys,math,collections as C
sys.path.insert(0,'/tmp/qw/x/r'); import mj
# each root on a member vs the wind of the same cycle: when seek began, when rooted, in shelter?
for S in('qr','qf'):
  for P in mj.load(f'/tmp/qw/{S}/p'):
    ev,mem=P['ev'],P['mem']
    seeks=[e for e in ev if e[2]=='shelter' and e[3] in('phase','seek')]
    for e in ev:
        if e[2]=='shelter' and e[3]=='hold' and not e[4].get('sheltered'):
            print(S,P['s'],round(e[0],1),mem[e[1]][:4],{k:e[4].get(k) for k in('why','nearest_centre_yd','spot_yd','eta_ms','seek_ms','picked_ms_ago','tank','victim')})
