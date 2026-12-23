"""every wind's ticks by cause: chain (wait point of an open gather), pulverize (escape from 1240280), root (Glacial Tomb 1241463 landed while the member was out of shelter), strafe, late (walked in after the wind began), open snow (no seek/none)"""
import sys,math,collections as C
sys.path.insert(0,'/tmp/qw/x/r'); import mj
src=open('/tmp/qy/exits.py').read(); exec(src[src.index('SH='):src.index('tot=')])
T=C.Counter();N=C.Counter()
for S in('qr','qf'):
  for P in mj.load(f'/tmp/qw/{S}/p'):
    ev=P['ev'];mem=P['mem'];W=[];cyc=C.defaultdict(set)
    for e in ev:
        x=e[4]
        if e[2]=='shelter' and 'ms_until_calm' in x and x.get('phase') in('warning','wind'):
            b=e[0]+x['ms_until_calm']/1000
            if not W or b>W[-1]+16: W.append(b)
    land=[e[0] for e in ev if e[2]=='timeline' and e[3]=='enemy_cast' and e[4].get('spell')==1241463]
    for b in W:
        a=b-11.2
        for g in mem:
            E=[e for e in ev if e[1]==g and a-9<=e[0]<=b+.5]
            t=[e[0] for e in E if e[2]=='damage' and e[3]=='taken' and e[4].get('spell')==1252825]
            if not t: continue
            pos=[(e[0],e[5],e[6]) for e in E if e[5] is not None]
            at=lambda q:min(pos,key=lambda p:abs(p[0]-q))
            esc=[(e[0],e[3],e[4].get('what')) for e in E if e[2]=='avoid' and e[4].get('spell_id')==1240280 or (e[2]=='avoid' and e[4].get('what')=='clear')]
            roots=[e[0] for e in E if e[2]=='avoid' and e[4].get('what')=='root_held']; un=[e[0] for e in E if e[2]=='avoid' and e[4].get('what')=='root_ended']
            straf=[e[0] for e in E if e[2]=='spacing' and e[4].get('what')=='strafe_for_cast' and e[4].get('side') in('left','right') and e[0]<b]
            pk=any(e[2]=='shelter' and e[3]=='target' for e in E)
            back=[p for p in pos if a<=p[0]<=b and any(math.dist(p[1:],(4475.6,-5399.1))<9 for _ in[0])]
            for q in t:
                r=next((x for x in reversed(roots) if x<=q),None); rooted=r is not None and not any(r<u<q-1 for u in un) and r>a-9
                escd=any(w=='ground' for z,_,w in esc if q-5<=z<=q)
                p=at(q)
                k='entry passage' if p[2]<-5545 and p[1]<4400 else 'squall/sentinel' if p[2]>-5300 else 'rooted' if rooted else 'pulverize' if escd else 'strafe' if any(q-4<z<q for z in straf) or any(z>a-6 for z in straf) else 'dead/raised' if any(e[2]=='death' for e in E) else 'other'
                T[S,P['lv'],k]+=1;N[S,P['lv'],k,P['s'],round(a),mem[g][:4]]+=1
for k,v in sorted(T.items()): print(k,v)
for k,v in sorted(N.items(),key=str):
    if k[2] in sys.argv[1:]: print(k,v)
