# Replay of BotHazard::WaitsForStrike / ChargeMeetsStrike over the recorded Poison Spear Volley hits: the straight way from where the
# member was clear (or stood at the cast) to where it was struck, against the recorded circles.
import sys,math,re; sys.path.insert(0,'readers'); sys.dont_write_bytecode=True
import mj,pickle
SN=pickle.load(open('snap.pkl','rb'))
R=4+1.5
def along(a,b,y):
    d=math.dist(a,b); s=min(1,y/d) if d>.01 else 1
    return (a[0]+(b[0]-a[0])*s,a[1]+(b[1]-a[1])*s)
def waits(c,r,land,a,b,v=7):
    if math.dist(a,c)<=r: return False
    ins=lambda s: math.dist(along(a,b,max(0,s)*v),c)<=r
    return ins(.35) and (ins(land-.3) or ins(land) or ins(land+.3))
def charge(c,r,land,a,b,v=25):
    p=along(a,b,v*(land+.3)); return math.dist(p,c)<r and math.dist(p,c)<math.dist(a,c)-.5
for s in('no','nb','mj'):
    for P in mj.load('pk/'+s):
        ev=P['ev']; seen=set()
        for i,e in enumerate(ev):
            if not(e[2]=='damage' and e[3]=='taken' and e[4]['spell']==1247030): continue
            snap=[((t-P['t0'])/1000,0,0,0,d) for t,d in SN[s] if d['trigger_spell_id']==1246986 and d['instance']==P['ins'] and e[0]-4<(t-P['t0'])/1000<e[0]]
            if not snap or (e[1],snap[-1][0]) in seen: continue
            S=snap[-1]; seen.add((e[1],S[0])); land=S[0]+2.5-S[4].get('cast_elapsed_ms',0)/1000
            cs=[tuple(map(float,m)) for m in re.findall(r'\((-?[\d.]+),(-?[\d.]+)\)',S[4]['players'])]
            mine=[x for x in ev[max(0,i-2500):i+1] if x[1]==e[1] and S[0]<=x[0]<=e[0] and x[5] is not None]
            hit=mine[-1][5:7] if mine else None
            cl=[x for x in mine if x[4].get('what')=='clear']; ab=[x for x in mine if x[3]=='move_ability']
            out=[]
            if cl and hit:
                t,p=cl[-1][0],cl[-1][5:7]
                h=None
                for k in range(0,40):
                    q=along(p,hit,.7*k); L=land-t-.1*k
                    if L<0: break
                    if any(waits(c,R+1,L,q,hit) for c in cs): h=k*.1; break
                out.append('clear %.2f s before landing, walk back held: %s'%(land-t,'after %.1f s'%h if h is not None else 'no'))
            for x in ab:
                if hit: out.append('%s %.2f s before landing, refused: %s'%(x[4].get('spell'),land-x[0],any(charge(c,R+1,land-x[0],x[5:7],hit) for c in cs)))
            if not out: out=['no clear, never out']
            print(s,P['s'],'%.1f'%e[0],P['mem'].get(e[1]),'circles',len(cs),'; '.join(out))
