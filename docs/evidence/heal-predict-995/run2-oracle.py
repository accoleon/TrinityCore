import re,sys,statistics as st
files=sys.argv[1:]
lines=[]
for f in files: lines+=open(f,errors='replace').read().splitlines()
timer=re.compile(r"^(\S+) DEBUGBot '(\w+)' enemy timer: 'Shadowy Attendant' \(entry 47231\) update_ic event 1 spell 12739 .*\[damage (\d+); store avg (\d+) over (\d+) hits; SpellInfo estimate (\d+)\]")
hit=re.compile(r"^(\S+) INFO spellhit: Shadowy Attendant guid \d+ spell 12739 -> (\w+) amount (\d+) absorbed (\d+)")
t0=None;rows=[]
for i,l in enumerate(lines):
    m=timer.match(l)
    if m and t0 is None:
        t0=(i,m.group(1),int(m.group(4)),int(m.group(5)))
    m=hit.match(l)
    if m: rows.append((i,m.group(1),m.group(2),int(m.group(3))+int(m.group(4))))
print("first timer line with store:",t0)
est=[int(timer.match(l).group(6)) for l in lines if timer.match(l)]
after=[r for r in rows if t0 and r[0]>t0[0]]
print("hits total",len(rows),"after t0",len(after))
if after:
    mean=st.mean(r[3] for r in after)
    print("hits after:",[r[3] for r in after])
    print("mean after %.1f, learned %.1f, learned/mean %.3f"%(mean,t0[2],t0[2]/mean))
    print("SpellInfo estimates: n=%d mean %.1f min %d max %d ; est mean/measured mean %.3f"%(len(est),st.mean(est),min(est),max(est),st.mean(est)/mean))
