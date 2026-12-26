# logs, first gather: when each damage dealer leaves the tank for the stand: its yards to the stand there, and the tank's; those that stay within 30 yd: '-'
import pickle,glob,math,bisect,statistics as S,re,subprocess
stops={}
for l in subprocess.run(['python3','logburst.py'],capture_output=True,text=True).stdout.splitlines():
    m=re.match(r'(\d+) stop ([\d.]+) press ([\d.]+)',l)
    if m: stops[m[1]]=(float(m[2]),float(m[3]))
A=[];O=[]
for f in sorted(glob.glob('log-*.pkl')):
    rid=f[4:-4]; D=pickle.load(open(f,'rb')); pl=D['pl']; 
    if rid not in stops or stops[rid][0]<15: continue
    stop=stops[rid][0]+2; P={}
    for e in D['ev']:
        if e[8] is not None and e[11] in pl: P.setdefault(e[11],[]).append((e[0],e[8]/100,e[9]/100))
    for v in P.values(): v.sort()
    def at(g,t):
        v=P.get(g,[]); i=bisect.bisect([z[0] for z in v],t)
        if i==0 or i==len(v) or v[i][0]-v[i-1][0]>8: return None
        a,b=v[i-1],v[i]; q=(t-a[0])/max(.001,b[0]-a[0]); return a[1]+q*(b[1]-a[1]),a[2]+q*(b[2]-a[2])
    tank=next((g for g,p in pl.items() if any(k in p['spec'] for k in('Brewm','Blood','Vengeance','Guardian','Protection'))),None); s=at(tank,stop)
    if not s: continue
    o=[]
    for g,p in pl.items():
        if g==tank or any(k in p['spec'] for k in('Holy','Restoration','Mistweaver','Discipline','Preservation')): continue
        seq=[(t,at(g,t),at(tank,t)) for t in range(int(stop)-26,int(stop)+1)]
        seq=[x for x in seq if x[1] and x[2]]
        # the last second it was nearer the tank than the stand
        last=None
        for t,a,b in seq:
            if math.dist(a,b)<=math.dist(a,s): last=(t-stop,math.dist(a,s),math.dist(b,s),math.dist(a,b))
        ap=max((math.dist(a,b) for t,a,b in seq),default=0)
        if last and ap>30: o.append(f"{p['spec'].split('-')[1][:8]} {last[0]:.0f}s way {last[1]:.0f} tank {last[2]:.0f}"); A.append(last[1]); O.append(-last[0])
        else: o.append(f"{p['spec'].split('-')[1][:8]} - (max {ap:.0f})")
    print(rid,'; '.join(o))
q=lambda v:[round(x) for x in S.quantiles(v,n=10)]
print('way to the stand at leaving, deciles',q(A),'n',len(A),'seconds before',q(O))
