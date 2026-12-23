"""chainwait.py: every wind start: ranged members and the healer the pull chain still ordered to a wait point outside the shelters, with the ticks each took after the order"""
import sys,math,collections as C
sys.path.insert(0,'/tmp/qw/x/r'); import mj
SH=None
exec([l for l in open('/tmp/qy/exits.py') if l.startswith('SH=')][0])
inside=lambda x,y: any(((x-a)/c)**2+((y-b)/d)**2<=1 for a,b,c,d in SH)
for S in('qr','qf'):
  for P in mj.load(f'/tmp/qw/{S}/p'):
    ev,mem=P['ev'],P['mem']; ho=sorted(e[0] for e in ev if e[2]=='shelter' and e[3]=='hold'); W=[]
    for t in ho:
        if not W or t-W[-1]>25: W.append(t)
    for w in W:
        for g,m in mem.items():
            if m[:4] in('Bloo',): continue
            o=None;op=False;hist=[]
            for e in ev:
                if e[0]>w+11: break
                if e[1]==g and e[2]=='controller' and e[3]=='order' and e[4].get('kind')=='pull_chain':
                    if e[4]['state'] in('issued','accepted'): o=(e[4].get('step'),e[4].get('spot_x'),e[4].get('spot_y')); op=True; at=e[0]
                    else:
                        op=False
                        if e[0]>w: hist.append(round(e[0]-w,1))
            t=[e[0] for e in ev if e[1]==g and e[2]=='damage' and e[3]=='taken' and str(e[4].get('spell')) in('1252825',) and w-1<e[0]<w+12]
            if o and t and (op or hist) : print(S,P['s'],round(w),m[:4],'ticks',len(t),'order',o[0],'open' if op else f'closed at {hist}','spot',(round(o[1]),round(o[2])),'spot sheltered',inside(o[1],o[2]))
