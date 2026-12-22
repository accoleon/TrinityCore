"""escapes.py PKL : each escape of a melee dealer from Rotten Ground that gave up its own target's reach (hold_relaxed): was there a spot out of every pool from which another
creature of the pack is in melee reach? Pools: every pool a member's own avoid row names, from its first row on for 20 s at most. Creatures: Group.pull.stand_pack rows."""
import pickle,sys,math,collections as Co,statistics as st
S=pickle.load(open(sys.argv[1],'rb')); R=4.0; CL=float(sys.argv[2]) if len(sys.argv)>2 else .5
n=Co.Counter(); near=[];cov=[];far=[]; took=[]
for k,s in S.items():
    if k=='ref': continue
    pools={}
    for u,q,f,d,x,y in s['X']:
        if f=='avoid.hazard' and d.get('what')=='ground' and d.get('spell_id')==1297701:
            key=(round(d['hazard_x'],1),round(d['hazard_y'],1)); a=pools.setdefault(key,[u,u]); a[1]=u
    packs=[(u,[tuple(map(float,z.split(':')[1:3]))+(int(z.split(':')[0]),) for z in d['units'].split(';') if z.count(':')>=3]) for u,q,f,d,x,y in s['X'] if f=='pull.stand_pack' and d.get('units')]
    for u,q,f,d,x,y in s['X']:
        if not(f=='avoid.hazard' and d.get('what')=='ground' and 0<u<40 and s['who'].get(q) in('Arms','Outlaw','Feral')): continue
        n['escapes']+=1
        if not d.get('hold_relaxed'): continue
        n['relaxed']+=1
        p=min(packs,key=lambda z:abs(z[0]-u))
        if abs(p[0]-u)>1: n['no pack row']+=1; continue
        P=[c for c,(a,b) in pools.items() if a<=u+.05 and u<=b+3]; reach=d['limit_yd'] if d['limit_yd']<9 else 6
        best=None
        for i in range(-24,25):
            for j in range(-24,25):
                X=x+i*.5;Y=y+j*.5
                if any(math.hypot(X-a,Y-b)<R+CL for a,b in P): continue
                m=min(math.hypot(X-c[0],Y-c[1]) for c in p[1])
                if m<=reach-.3:
                    w=math.hypot(i*.5,j*.5)
                    if best is None or w<best: best=w
        took.append(min(math.hypot(d['spot_x']-c[0],d['spot_y']-c[1]) for c in p[1])<=reach)
        chosen=math.hypot(d['spot_x']-x,d['spot_y']-y)
        if best is None: n['no spot in reach of any creature']+=1
        else: n['a spot in reach']+=1; near.append(best); far.append(chosen)
        cov.append(len(P))
print(dict(n),'pools live at them p50',st.median(cov)); 
if near: print('nearest such spot, yd from the member p50/75/90',[round(sorted(near)[int(len(near)*p)],1) for p in(.5,.75,.9)],'the spot taken p50',round(st.median(far),1))
print('the spot taken is in melee reach of a creature: %d of %d (%.2f)'%(sum(took),len(took),sum(took)/len(took)))
