"""trace.py SET-LABEL from to [step]: positions and what each member stands beside, and the controller's rows."""
import sys,pickle,math,collections as C
from held import at,W
a,l=sys.argv[1].split('-');lo,hi=float(sys.argv[2]),float(sys.argv[3]);st=float(sys.argv[4]) if len(sys.argv)>4 else 1
S=next(S for S in pickle.load(open(W+f'keys-{a}.pkl','rb')) if S['label']==l);P=S['pos'];SP={250:'Blood',65:'Holy',71:'Arms',262:'Ele',261:'Sub'}
nm={g:SP.get(int(m[1]),m[1]) for g,m in S['members'].items()};by={m[0]:nm[g] for g,m in S['members'].items()}
O=[S['tank'],S['healer']]+[g for g in nm if g not in(S['tank'],S['healer'])]
heldat={g:[] for g in nm}
for x in S['ev']:
    if x[3]=='hazard' and x[4].get('what') in('root_held','root_ended'): heldat[x[1]].append((x[0],x[4]['what']=='root_held'))
def held(g,t):
    r=[h for y,h in heldat[g] if y<=t];return bool(r) and r[-1]
av=[u for u in P if S['unit'].get(u,(0,))[0]==241869]
E=sorted(((x[0],x) for x in S['ev'] if lo<=x[0]<=hi),key=lambda x:x[0])
drop={'order','leg','cast','cast_verified','aura','stand_pack','defensive_forecast','hazard_','posture_','assist','entry','cast_unverified','defensive_hold','learn_cast','melee_side_facing','controller_end','cone','pack_turn','defensive_hit','nothing','kill_','deadly','defensive','stand_focus','engaged_','burst_window','guard_window','walk_reject','out_of_melee','move_gate','defensive_worth','carried_ahead','window','cast_refused','external_wait','heal_','defensive_order','blow_heal','z','claim','release_','reach','interrupts_short','given','refused_','capacity','sync','finish_order','followup','threat_hold','enemy_cast','enemy_cast_end','round'}
t=lo;i=0
while t<=hi:
    print('%.1f'%t,' '.join('%s(%s%d,%d %d%%%s)'%(nm[g],'',*(q[:2]),q[2],' HELD' if held(g,t) else '') if (q:=at(P[g],[x[0] for x in P[g]],t)) else nm[g]+'?' for g in O),'| AV',*[('%d,%d'%q[:2]) for u in av if (q:=at(P[u],[x[0] for x in P[u]],t))])
    while i<len(E) and E[i][0]<t+st:
        x=E[i][1];i+=1
        if x[3] in drop or x[2] in("facing","rotation","metrics","consumable","dispel"): continue
        d=x[4];s=' '.join(f'{k}={round(v,1) if isinstance(v,float) else v}' for k,v in d.items() if k not in('group','instance_id','x','y','z') and v not in('',0,False,None) and not k.endswith('_z'))
        print('      %.1f %s %s.%s %s'%(x[0],nm.get(x[1],'-'),x[2],x[3],s[:230]))
    t+=st
