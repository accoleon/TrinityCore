# one merged event line per "+Hunt Progress" with the nearby signals, and the crystal's state (cold/warm/hot)
import json,re,sys,numpy as np
def states(v):
    a=np.fromfile(f'/tmp/i1378j-w/crop/{v}.bgr',np.uint8); n=len(a)//60000; a=a[:n*60000].reshape(n,100,200,3).astype(int)
    r=a[:,38:56,93:107]; R=np.median(r[...,2],(1,2)) if 0 else r[...,2].mean((1,2)); C=r[...,:2].mean((1,2,3)); return R,C
def load(v):
    return [json.loads(l) for l in open(f'/tmp/i1378j-w/o2/{v}.jsonl') if l.endswith('\n')]
SIG=[('PROG','c',r'hunt\s*prog'),('AMB','c',r'^.?ambushed'),('FLEE','c',r'fallback'),('WQ','c',r'worldquest\s*comp|world quest comp'),('REVEAL','c',r'crystal\s*burn|map\s*to\s*view'),
 ('DISARM','c',r'disarm'),('OPEN','c',r'^opening'),('REMN','c',r'^\W*\d+\s*remnant'),('SLAIN','c',r'slain'),('COAL','c',r'coalesc'),('RIPO','c',r'ripost'),('DEAD','c',r'release|resurrect')]
def tl(v):
    fr=load(v); last={}; ev=[]; cnt=[]
    for t,L in fr:
        for k,x,y,s,c in L:
            for n,w,p in SIG:
                if k==w and re.search(p,s,re.I):
                    if t-last.get(n,-99)>(2.6 if n in('PROG','DISARM','OPEN','REMN') else 8): ev.append([t,n,s[:40]])
                    last[n]=t
        # broken trap / currency chat lines: count per frame
        m=[s for k,x,y,s,c in L if k=='m']
        cnt.append((t,sum(bool(re.search(r'broken\s*trap',s,re.I)) for s in m),sum(bool(re.search(r'receivecurr|receive curr|remnant of',s,re.I)) for s in m)))
    return ev,cnt
if __name__=='__main__':
    for v in sys.argv[1:]:
        ev,cnt=tl(v); print('==',v); print('  '.join(f"{t:g}:{n}" for t,n,s in ev))
