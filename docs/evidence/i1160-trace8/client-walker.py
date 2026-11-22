# Item 1160 trace 8: part 5 client walker (archive i1160-mmaps/part5/client-walker.py, md5 0c251eaf3c51645ba312876bb4b418d6) with SLICE/CHAR from the environment.
# Usage (repo root): SLICE=<slice> CHAR=<name> python3 client-walker.py "x,y" ["x,y" ...]; position = saveall + characters row.
import subprocess, math, sys, json
import os
S=os.environ.get('SLICE','slice-i1160c'); NAME=os.environ.get('CHAR','Mabel'); O='tools/observe/observe'
def sh(*a): return subprocess.run(list(a), capture_output=True, text=True).stdout
def state():
    sh(O,S,'console','saveall')
    v=sh(O,S,'db',"SELECT ROUND(position_x,2), ROUND(position_y,2), ROUND(position_z,2), ROUND(orientation,3) FROM characters WHERE name='"+NAME+"'").strip().splitlines()[-1].split()
    return tuple(map(float,v))
def turn_to(target):
    for _ in range(3):
        x,y,z,o=state()
        d=(target-o+math.pi)%(2*math.pi)-math.pi
        if abs(d)<0.08: return
        n=max(1,round(abs(d)/0.05))
        key='Left' if d>0 else 'Right'
        while n>0:
            k=min(n,25); sh('./client.sh',S,'key',*([key]*k)); n-=k
        sh(O,S,'wait','--for','1')
def run(sec):
    # Trace 8: autorun (Num_Lock toggles TOGGLEAUTORUN) instead of holding both mouse buttons.
    sh('./client.sh',S,'key','Num_Lock'); __import__('time').sleep(sec)
    sh('./client.sh',S,'key','Num_Lock'); __import__('time').sleep(0.7)
pts=[tuple(map(float,p.split(','))) for p in sys.argv[1:]]
for n,(tx,ty) in enumerate(pts):
    stall=0
    for it in range(int(__import__("os").environ.get("TRIES","8"))):
        x,y,z,o=state(); dist=math.hypot(tx-x,ty-y)
        if dist<2.0: break
        turn_to(math.atan2(ty-y,tx-x)%(2*math.pi))
        run(max(0.15,min(dist/7.0-0.2,2.5)))
        x2,y2,z2,o2=state(); moved=math.hypot(x2-x,y2-y)
        print(f"  leg to pt({tx},{ty}) try {it}: ({x},{y},{z}) -> ({x2},{y2},{z2}) moved {moved:.1f} left {math.hypot(tx-x2,ty-y2):.1f}", flush=True)
        if moved<0.5:
            stall+=1
            if stall>=2: print(f"STOP: stuck before ({tx},{ty})"); sys.exit(0)
        else: stall=0
    x,y,z,o=state(); print(f"REACHED pt{n} ({tx},{ty}): at ({x},{y},{z})", flush=True)
