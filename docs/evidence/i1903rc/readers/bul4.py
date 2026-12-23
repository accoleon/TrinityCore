# every hit 432607 absorbed on a bearer: seconds since the bulwark landed or was last hit, against the amount absorbed and whether health was lost (the shield was used up)
import sys, collections as C; sys.path.insert(0,'/tmp/rc/ev/i1903qz/readers'); import mj
R=[]
shown=0
for d in ('/tmp/rc/pz','/tmp/rc/pr'):
    for P in mj.load(d):
        on={}; last={}
        for e in P['ev']:
            g=e[1]
            if e[2:4]==('metrics','aura') and e[4].get('spell')==432496:
                if e[4]['what']=='remove': on.pop(g,None)
                else: on[g]=e[0]; last[g]=None
            elif e[2:4]==('damage','taken') and '432607' in str(e[4].get('absorbs')) and g in on:
                a=[int(z.split(':')[1]) for z in e[4]['absorbs'].split(',') if z.startswith('432607')][0]
                if shown<2: print({k:v for k,v in e[4].items()}); shown+=1
                full=(e[4].get('health_removed') or 0)>0
                R.append((P['mem'].get(g),round(e[0]-on[g],1),None if last[g] is None else round(e[0]-last[g],1),a,full)); last[g]=e[0]
print(len(R))
b=C.defaultdict(list)
for s,t,l,a,f in R:
    if f and s=='Holy' and l is None: b[int(t//2)*2].append(a//1000)
for k in sorted(b): print('first hit after',k,'s: n',len(b[k]),'median',sorted(b[k])[len(b[k])//2],'k  max',max(b[k]))
b=C.defaultdict(list)
for s,t,l,a,f in R:
    if f and s=='Holy' and l is not None and l>=4: b[int(l//4)*4].append(a//1000)
for k in sorted(b): print('gap since last hit',k,'s: n',len(b[k]),'median',sorted(b[k])[len(b[k])//2],'k  max',max(b[k]))
