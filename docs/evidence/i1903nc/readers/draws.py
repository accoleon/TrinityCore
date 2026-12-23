"""draws.py PICKLES: every draw of the tank (`pull.chain` result draw): whether the worn proc's circle (10 yd, the instant margin 1, the creature's reach 1.5) round the drawn creature
reaches one nobody had pulled that is not of its pack, and the creature of the same pack (engaged within 0.3 s of it) that is drawn instead, the nearest in the taunt's 30 yd first."""
import pickle,sys,math,os
R=12.5
for f in sorted(os.listdir(sys.argv[1])):
    P=pickle.load(open(f'{sys.argv[1]}/{f}','rb')); ev=P['ev']; first={}
    for t,g,a,b,q,x,z in ev:
        if a=='pull' and b=='engaged' and q.get('spawn_id'): first.setdefault(q['spawn_id'],(t,q['x'],q['y'],q['name'],q.get('in_pack')))
    n=reach=changed=0; rows=[]
    for t,g,a,b,q,x,z in ev:
        if not(a=='pull' and b=='chain' and q.get('result')=='draw' and q.get('spawn_id') in first and x): continue
        s=q['spawn_id']; me=first[s]; n+=1
        if me[0]<t-.5: continue
        pack=[k for k,v in first.items() if abs(v[0]-me[0])<.3 and math.dist(v[1:3],me[1:3])<20]
        near=lambda k:[o for o,v in first.items() if o not in pack and v[0]>t+.3 and not v[4] and math.dist(v[1:3],first[k][1:3])<=R]
        if not near(s): continue
        reach+=1; alt=sorted((math.dist((x,z),first[k][1:3]),k) for k in pack if k!=s and not near(k) and math.dist((x,z),first[k][1:3])<=30)
        changed+=bool(alt); rows.append((round(t),me[3],s,'reaches',near(s),'joined after',[round(first[o][0]-t,1) for o in near(s)],'instead',alt and (first[alt[0][1]][3],alt[0][1],round(alt[0][0]))))
    print(P['s'],P['lv'],'draws',n,'reach one off the pull',reach,'another drawn',changed); [print('   ',r) for r in rows]
