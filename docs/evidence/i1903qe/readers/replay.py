"""replay.py SETDIR...: each `tank` stand of the recorded keys against the rule of BotPullApproachOrders::LeaveDrawPlace, on spawn places only
(no map: ground, sight and walls are not tested, so a found place is an upper bound). A place is clear when every waiting standing creature is
AGGRO + 5 + 8 yd or more away. Prints the stands the rule moves: distance of the nearest waiting creature there, the ring of the first clear
place and the nearest waiting creature at it."""
import pickle,os,sys,math,collections as C
AGGRO=16.5; NEED=AGGRO+5+8
pos=C.defaultdict(list);Ps=[]
for S in sys.argv[1:]:
  for f in sorted(os.listdir(S)):
    if len(f)==6:
      P=pickle.load(open(f'{S}/{f}','rb'));P['S']=S;Ps.append(P)
      for e in P['ev']:
        if e[2]=='pull' and e[3]=='engaged' and e[4]['spawn_id']: pos[e[4]['spawn_id'],e[4]['name']].append((e[4]['x'],e[4]['y']))
home={}
for k,v in pos.items():
    c=C.Counter((round(a),round(b)) for a,b in v);h,n=c.most_common(1)[0]
    if (n<=1 and len(v)>2) or n<=len(v)*0.34: continue
    home[k]=[a for a in v if (round(a[0]),round(a[1]))==h][0]
n=t=0
for P in Ps:
    dead=set();eng=set()
    for e in P['ev']:
        s,g,ff,y,d=e[:5]
        if ff=='wipe' and y=='wipe': eng=set()
        if ff=='pull' and y=='kill' and d['spawn_id']: dead.add(d['spawn_id'])
        if ff=='pull' and y=='engaged' and d['spawn_id']: eng.add(d['spawn_id'])
        if ff=='pull' and y=='chain' and d['result']=='stand' and d['kind']=='tank':
            t+=1
            w=[h for k,h in home.items() if k[0] not in dead|eng]
            near=lambda x,y:min((math.hypot(a-x,b-y) for a,b in w),default=99)
            x0,y0=d['x'],d['y'];here=near(x0,y0)
            if here>=NEED: continue
            n+=1;out=None
            for r in range(5,26,5):
                for b in range(12):
                    x=x0+r*math.cos(b*math.pi/6);yy=y0+r*math.sin(b*math.pi/6)
                    if near(x,yy)>=NEED: out=(r,round(near(x,yy),1));break
                if out: break
            print(P['S'],P['s'],round(s,1),'waiting creature at %.1f yd'%here,'-> clear place' if out else '-> none within 25 yd',*(('%d yd away, waiting creature at %.1f'%out,) if out else ()))
print('tank stands',t,'moved or beside',n)
