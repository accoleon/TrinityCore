import re,sys,math
for f in sys.argv[1:]:
    M={};n=C=0
    D=[]
    for l in open(f):
        m=re.search(r"\[(\d+)\] i(\d+) Nalorakk: Echoing Maul mark expires on (\w+) at \(([\d.-]+), ([\d.-]+)\)",l)
        if m: M[m[2],m[3]]=(int(m[1]),float(m[4]),float(m[5]))
        m=re.search(r"\[(\d+)\] i(\d+) Echoing Maul 1242887 by Echo of Nalorakk at \(([\d.-]+), ([\d.-]+)\) hits [1-9]\d*: (.*)",l)
        if m: D.append((int(m[1]),m[2],float(m[3]),float(m[4]),m[5].strip().split(", ")))
    r=[]
    for t,i,x,y,ns in D:
        for q in ns:
            k=M.get((i,q))
            if k and abs(k[0]-t)<300: r.append(round(math.dist((x,y),k[1:]),1))
    print(f.split("/")[-2:],"bearers struck by an Echo",len(r),"past 8 yd",sum(v>8 for v in r),sorted(r))
