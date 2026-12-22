#!/usr/bin/env python3
"""threads.py PID SECONDS: every 20 ms each busy thread's state, wait channel, major faults and runqueue delay; a
stretch of 100 ms or more in state D, or runnable without running, is one line"""
import os,sys,time
pid=int(sys.argv[1]); end=time.monotonic()+float(sys.argv[2]); T={}
def rd(p):
    try: return open(p).read()
    except OSError: return ''
tids=[int(t) for t in os.listdir(f'/proc/{pid}/task')]
prev={}
while time.monotonic()<end:
    now=int(time.monotonic()*1000)
    for t in list(tids):
        b=f'/proc/{pid}/task/{t}/'; s=rd(b+'stat')
        if not s: continue
        f=s[s.rindex(')')+2:].split(); st=f[0]; maj=int(f[9]); cs=rd(b+'schedstat').split() or ['0','0','0']
        run,delay=int(cs[0]),int(cs[1])
        key='D' if st=='D' else 'R' if st=='R' else None
        o=T.get(t)
        p=prev.get(t); prev[t]=(run,delay,maj)
        stuck=key=='D' or (key=='R' and p and run-p[0]<2_000_000)
        if stuck:
            w=rd(b+'wchan') if key=='D' else 'runnable'
            if o: o[1]=now; o[2][w]=o[2].get(w,0)+1
            else: T[t]=[now,now,{w:1},delay,maj]
        elif o:
            if o[1]-o[0]>=100: print(f"{t} from_ms={o[0]} to_ms={o[1]} len={o[1]-o[0]} {o[2]} delay_ms={(delay-o[3])//1000000} majflt={maj-o[4]}",flush=True)
            del T[t]
    time.sleep(0.02)
