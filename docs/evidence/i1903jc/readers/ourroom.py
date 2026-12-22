import re,sys,math,collections as C
E=C.OrderedDict(); e={}
for l in open(sys.argv[1]):
    m=re.search(r"\[(\d+)\] i(\d+) (.*)",l)
    if not m: continue
    t,i,s=int(m[1]),m[2],m[3]
    if "Nalorakk: engaged by" in s and i not in e: e[i]=t; E[i]=([],[])
    if i not in e: continue
    q=re.search(r"mark expires on \w+ at \(([\d.-]+), ([\d.-]+)\)",s); z=re.search(r"Zul'jarra leaps behind (\w+) to \(([\d.-]+), ([\d.-]+)\)",s)
    f=lambda x,y:"%d:%d/%.0f"%((t-e[i])/1000,math.degrees(math.atan2(y+4850,x-4992)),math.hypot(x-4992,y+4850))
    if q: E[i][1].append(f(float(q[1]),float(q[2])))
    if z: E[i][0].append(f(float(z[2]),float(z[3])))
for i in E: print("i"+i,"cover",*E[i][0][:9]); print("   echoes",*E[i][1][:21])
