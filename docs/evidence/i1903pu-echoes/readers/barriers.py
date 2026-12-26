"""Per Onslaught: Zul'jarra's place, settled Echoes near it, the slashes during it. Usage: barriers.py Server.log"""
import re,sys,math,collections as C
ech=C.defaultdict(dict); cur={}; out=[]
for l in open(sys.argv[1],errors='replace'):
    m=re.search(r'\[(\d+)\] i(\d+) (.*)',l)
    if not m: continue
    t,i,s=int(m[1]),m[2],m[3]
    if 'engaged by' in s or 'evades' in s: ech[i].clear(); 
    if m2:=re.search(r'mark expires on (\S+) at \(([-\d.]+), ([-\d.]+)\).*Echo of Nalorakk Creature\S+-(\w+)$',s): ech[i][m2[4]]=(float(m2[2]),float(m2[3]),m2[1])
    if m2:=re.search(r'-(\w+) vanishes',s): ech[i].pop(m2[1],None)
    if m2:=re.search(r"leaps behind (\S+) to \(([-\d.]+), ([-\d.]+)",s):
        z=(float(m2[2]),float(m2[3])); near=sorted((round(math.dist(z,e[:2]),1),e[0],e[1],e[2]) for e in ech[i].values())
        cur[i]=[t,i,z,near,[]]; out.append(cur[i])
    if 'Spectral Slash 1255577 on' in s and i in cur: cur[i][4].append((round((t-cur[i][0])/1000,1),re.search(r'on (\S+) at',s)[1][:6]))
for t,i,z,near,sl in out: print(i,t/1000,z,'near',[n[0] for n in near[:5]],'SLASH' if sl else '',sl)
