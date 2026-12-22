"""fury.py LOGDIR SERVERLOG.zst...: seconds from the aura Fury of the War God 1243002 to the first Echoing Fury 1243408 of each Fury, the logs and ours
(our Server.log line "at 100 energy" is the cast; the aura follows it 1 s later)."""
import sys,glob,re,subprocess,statistics as S
from common import log
a=[]
for p in sorted(glob.glob(sys.argv[1]+"/[BG]*.pkl")):
    r=log(p); h=[x[0] for x in r["hits"] if x[2]==1243408]
    for t in (x[0] for x in r["casts"] if x[2]==1243002):
        v=[y for y in h if t<y<t+30]
        if v: a.append(min(v)-t)
b=[]; at={}
for f in sys.argv[2:]:
    for l in subprocess.run(["zstdcat",f],capture_output=True,text=True,errors="replace").stdout.splitlines():
        m=re.search(r"\[(\d+)\] i(\d+) .*?(at 100 energy|Echoing Fury 1243408 on)",l)
        if not m: continue
        if m[3][0]=="a": at[m[2]]=int(m[1])
        elif m[2] in at: b.append((int(m[1])-at.pop(m[2]))/1e3-1)
for n,v in(("logs",a),("ours",b)): print(n,len(v),"median %.2f, %.2f to %.2f"%(S.median(v),min(v),max(v)))
