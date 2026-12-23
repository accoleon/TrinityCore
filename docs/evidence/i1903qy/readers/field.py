"""field.py: the snow field (first blow of route pull 16/17 to the first of 25/26/27) in the +20 keys and the +21 log: total damage, damage a second of fight,
creatures struck at once, lifetime of creatures, and per dealer the seconds of fight without a blow, by what the member did"""
import sys,json,math,collections as C,statistics as st
sys.path.insert(0,'/tmp/qw/x/r'); import mj,keys
IDS={241869,241874,241872,241911,241876,246591}
def show(n,a,b,done,fightsec):
    d=[x for x in done if a<=x[0]<b and x[1]!=None]
    tot=sum(x[4] for x in d); by=C.Counter(); per=C.Counter(); crea=C.defaultdict(lambda:[1e9,0,0])
    sec=C.defaultdict(set)
    for t,sp,npc,key,am in d:
        by[sp]+=am; per[npc]+=am; c=crea[key]; c[0]=min(c[0],t); c[1]=max(c[1],t); c[2]+=am
        if npc!=246591: sec[int(t)].add(key)
    F=len(fightsec); at=C.Counter(min(len(sec[s]),12) for s in fightsec)
    big=[c for k,c in crea.items() if c[2]>3e6]
    print(f"{n} {a:.0f}-{b:.0f} fight {F}s damage {tot/1e6:.0f}M = {tot/1e6/max(F,1):.2f}M/s | creatures {len(big)} life median {st.median(c[1]-c[0] for c in big):.0f}s | struck a second mean {sum(k*v for k,v in at.items())/max(F,1):.1f} | "
      +' '.join(f"{k[:4]} {v/1e6/F:.2f}" for k,v in by.most_common(5))+' | tombs %.0fM'%(per[246591]/1e6)+f" | seconds with 0:{at[0]} 1-2:{at[1]+at[2]} 3-5:{at[3]+at[4]+at[5]} 6+:{sum(v for k,v in at.items() if k>5)}")
    print('      ten-second damage',[round(sum(x[4] for x in d if s<=x[0]<s+10)/1e7,1) for s in range(int(a),int(b),10)])
    idle={}
    for m in by:
        g={int(x[0]) for x in d if x[1]==m}; idle[m[:4]]=sum(1 for s in fightsec if not({s-1,s,s+1}&g))
    print('      seconds with no blow',idle)
R=json.load(open('/tmp/qy/ref21.json'))
done=[(x[0],x[1],x[2],x[3],x[5]) for x in R['done']]
sp=keys.spans([x[0] for x in done]+[x[0] for x in R['taken'] if x[2]])
fs=[s for s in range(570,735) if any(a<=s<=b for a,b in sp)]
show('log +21',570,735,done,fs)
for S in('qr','qf'):
  for P in mj.load(f'/tmp/qw/{S}/p'):
    if P['lv']!=20: continue
    o=keys.build(P); pl=o['pulls']; f=lambda r: min(x[0] for x in pl[r]) if pl.get(r) else None
    A=[f(r) for r in(16,17) if f(r)]; B=[f(r) for r in(25,26,27) if f(r)]
    if not A or not B: continue
    a,b=min(A),min(B)
    done=[(e[0],P['mem'].get(e[1]),e[4].get('target_entry'),e[4].get('target_guid'),e[4]['amount']) for e in P['ev'] if e[2]=='damage' and e[3]=='done' and e[1] in P['mem']]
    show(S+' '+P['s'],a,b,done,[s for s in range(int(a),int(b)) if o['cls'][s]=='fight'])
