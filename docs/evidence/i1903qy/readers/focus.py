"""focus.py: whom the damage dealers strike with their single-target spells while an Avatar of Determination and at least three others live: share on the Avatar, the target's rank by health left among those struck"""
import sys,json,collections as C
sys.path.insert(0,'/tmp/qw/x/r'); import mj
ST={'Elem':(117014,51505,285452,188196),'Subt':(196819,441776,53,185438),'Arms':(12294,7384,163201,281000,260798)}
def go(n,d,hp):
    U={}
    for t,sp,npc,key,am,s in d:
        if npc in hp: u=U.setdefault(key,[t,t,0,npc]); u[1]=t; u[2]+=am
    for av,(a,b,h,npc) in U.items():
        if npc!=241869 or b-a<10: continue
        left={k:hp[v[3]] for k,v in U.items()}; on=C.Counter();al=C.Counter();rk=C.defaultdict(C.Counter)
        for t,sp,npc2,key,am,s in d:
            if key in left:
                alive=[k for k,v in U.items() if v[0]<=t<=v[1]]
                if a<=t<=b and len(alive)>=4:
                    for m,ids in ST.items():
                        if sp.startswith(m) and s in ids:
                            al[m]+=1; on[m]+=key==av; r=sorted(alive,key=lambda k:-left[k]).index(key) if key in alive else 99; rk[m][U[key][3]]+=1
                left[key]-=am
        if al: print(n,round(a),round(b),{m:f"{on[m]}/{al[m]}" for m in al},{m:dict(rk[m].most_common(3)) for m in rk})
H={241869:40.9e6,241874:17.6e6,241872:22.5e6,241911:18.4e6,241876:19.4e6}
for f,n,k in(('/tmp/qy/ref21.json','log+21',1),('/home/accoleon/wowmidnight-runtime/evidence/i1903qr/work/ref.json','log+24',1.33)):
    R=json.load(open(f)); go(n,[(x[0],x[1],x[2],x[3],x[5],x[4]) for x in R['done']],{a:b*k for a,b in H.items()})
for S in('qr','qf'):
  for P in mj.load(f'/tmp/qw/{S}/p'):
    k=.908 if P['lv']==20 else 1.33
    go(S+' '+P['s'],[(e[0],P['mem'].get(e[1]),e[4].get('target_entry'),e[4].get('target_guid'),e[4]['amount'],e[4].get('spell')) for e in P['ev'] if e[2]=='damage' and e[3]=='done' and e[1] in P['mem']],{a:b*k for a,b in H.items()})
