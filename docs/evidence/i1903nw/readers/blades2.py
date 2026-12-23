# around each trash use: creatures struck in 4 s steps from -24 s to +48 s, by side; and the best 16 s start within -30..+60 s
import sys; sys.path[:0]=['/tmp/nw/r']
import io,contextlib
with contextlib.redirect_stdout(io.StringIO()): from blades import *
def prof(src,dur):
    P=[];best=[]
    for p,ts in src:
        d=p['d'];T=[x[0] for x in d]
        w=C.defaultdict(set)
        for x in d: w[int(x[0]//2)].add(x[4])
        f=lambda t:len(w.get(int(t//2),()))
        m=lambda t:sum(f(t+i) for i in range(0,dur,2))/(dur/2)
        tt=[]
        for t in sorted(ts):
            if not tt or t-tt[-1]>15: tt.append(t)
        for t in tt:
            v=d[bisect.bisect_left(T,t):bisect.bisect_left(T,t+dur)]
            if any(x[5] in BOSS for x in v): continue
            P.append([f(t+i) for i in range(-24,50,4)]); c=[(m(t+i),i) for i in range(0,61,2)]
            b=max(c); best.append((m(t),b[0],b[1]))
    print('   creatures at -24..+48:',' '.join('%.1f'%(S.mean(x[i] for x in P)) for i in range(len(P[0]))))
    print('   own window %.1f, best start in the next 60 s %.1f; uses with a window at least 1.5 times larger %.0f%%, median wait to it %.0f s'%(S.mean(b[0] for b in best),S.mean(b[1] for b in best),100*sum(b[1]>1.5*b[0]+1 for b in best)/len(best),S.median([b[2] for b in best if b[1]>1.5*b[0]+1] or [0])))
for s,cast,buff,dur in(('Rogue-Subtlety',121471,121471,16),('Warrior-Arms',107574,107574,20),('Shaman-Elemental',114050,1219480,15)):
    print('==',s)
    print('logs');prof([(X[s],[x[0] for x in X[s]['a'] if x[2]==buff and x[1]=='applybuff']) for r,X in D['ref'].items() if s in X and r!='27596246'],dur)
    o=[]
    for k,X in D['ours'].items():
        g=X[s]['g'];base=t0(g)/1000-X[s]['d'][0][0]
        o.append((X[s],[t/1000-base for t, in db.execute("select t from event where run_id=3 and guid=? and type='cast_verified' and json_extract(payload,'$.spell')=?",(g,cast))]))
    print('ours');prof(o,dur)
