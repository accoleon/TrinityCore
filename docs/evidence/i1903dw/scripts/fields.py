import re
from collections import defaultdict
for log in("ours/j1.log","ours/j2.log"):
    live=defaultdict(dict)
    for l in open(log,errors="replace"):
        m=re.search(r"\[(\d+)\] i(\d+) (.*)",l)
        if not m: continue
        i,s=m[2],m[3]
        if "Nalorakk: engaged" in s: live[i]={}
        x=re.search(r"mark expires on \w+ at \(([-\d.]+), ([-\d.]+)\).*Echo of Nalorakk (\S+)",s)
        if x: live[i][x[3]]=(float(x[1]),float(x[2]))
        x=re.search(r"Echo of Nalorakk (\S+) vanishes",s)
        if x: live[i].pop(x[1],None)
        x=re.search(r"Echoing Maul marks 3 of \d players \(.*?\): (.*)",s)
        if x and len(live[i])>=6:
            P=re.findall(r"\(([-\d.]+), ([-\d.]+)\)",x[1]); print(log,i,len(live[i]),list(live[i].values()),"marked",P)
