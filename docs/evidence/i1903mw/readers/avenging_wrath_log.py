import os, sys
sys.path.insert(0, os.path.dirname(__file__))
import abil
mpc=abil.mpc
for rid,r,end in abil.refs(['26968381','22980036','27681167']):
    pl,own=r.players(),r.owner()
    for o,p in pl.items():
        if p['spec']!='Paladin-Holy': continue
        T=[];n=[0,0];c=[0,0]
        for e in mpc.ref_damage_events(r,0,end):
            if e.get('sourceID')==o and e['type']=='damage' and e.get('buffs'):
                b='31884' in e['buffs'].split('.'); t=r.fs(e['timestamp']); T.append((t,b)); 
                if e['abilityGameID']==81297: c[b]+=1
        iv=[];
        for t,b in T:
            if b:
                if iv and t-iv[-1][1]<4: iv[-1][1]=t
                else: iv.append([t,t])
        print(rid,'windows',len(iv),[round(b-a) for a,b in iv],'sum',round(sum(b-a for a,b in iv)),'of',round(T[-1][0]-T[0][0]),'Consecration on/off',c[1],c[0])
