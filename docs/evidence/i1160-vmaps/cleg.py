import subprocess, math, sys, time
S='slice-i1160c'; O='tools/observe/observe'
def sh(*a): return subprocess.run(list(a), capture_output=True, text=True).stdout
def pos():
    sh(O,S,'console','saveall')
    out=sh(O,S,'db',"SELECT ROUND(position_x,2), ROUND(position_y,2), ROUND(position_z,2) FROM characters WHERE name='Rayna'").strip().splitlines()[-1].split()
    return tuple(map(float,out))
def go(x,y,z,o):
    r=sh('./client.sh',S,'type',f'.go xyz {x} {y} {z} 33 {o:.3f}'); sh(O,S,'wait','--for','3'); return r.strip()
def run(sec):
    sh('./client.sh',S,'button','left','press'); sh('./client.sh',S,'button','right','press'); sh(O,S,'wait','--for',str(sec))
    sh('./client.sh',S,'button','right','release'); sh('./client.sh',S,'button','left','release'); sh(O,S,'wait','--for','1')
start=tuple(map(float,sys.argv[1:4])); wps=[tuple(map(float,w.split(','))) for w in sys.argv[4:]]
print('go', go(*start, 0.0)); p=pos(); print('start', p)
for (wx,wy,sec) in wps:
    o=math.atan2(wy-p[1], wx-p[0]) % (2*math.pi)
    go(p[0],p[1],p[2]+0.3,o); run(sec); p=pos(); print(f'leg toward ({wx},{wy}) {sec}s o={o:.2f} -> {p}')
