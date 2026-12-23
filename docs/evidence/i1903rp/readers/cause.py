import pickle,math
from collections import Counter,defaultdict
from norm import at
G=[g for g in pickle.load(open('gathers.pkl','rb')) if g['side']=='ours' and g['stand'] and g['stand']-g['contact']>=5]
C=defaultdict(float);tot=0;n=len(G); W=defaultdict(float)
for g in G:
    R=[(t,d.get('result')) for t,d in g['rows'] if d.get('result')!='party_approach']
    def st(t):
        """the run's state at t: last chain row of the walk"""
        s='no gather yet'; sec=False
        for tt,r in R:
            if tt>t: break
            if r in('begin',): s='walk'
            if r=='target': s='walk'
            if r in('draw',): s='at pack' 
            if r in('stand',): s='run stand'
            if r in('regroup',): s='walk'
            if r in('jail_wait',): s='jail'
            if r in('gathered','ended','timeout','way_pull','tank_health','collapse_bound'): s='run stand'
            if r=='secure_begin': sec=True
            if r in('secure_held','secure_bound'): sec=False
        return 'secure' if sec and s!='run stand' else s
    t=g['contact']
    while t+.5<=g['stand']:
        a,b=at(g['track'],t),at(g['track'],t+.5); v=math.dist(a,b)*2 if a and b else 7
        s=st(t+.25); C[s,'stop' if v<3 else 'slow 3-6' if v<6 else 'run']+=.5; W[s]+=.5; tot+=.5; t+=.5
print(n,'gathers',tot,'s')
for s in W: print(f'{s:15s} {W[s]/n:5.2f} s a gather; stopped {C[s,"stop"]/n:4.2f}, 3-6 yd/s {C[s,"slow 3-6"]/n:4.2f}, run {C[s,"run"]/n:4.2f}')
