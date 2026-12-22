"""healer.py DIR DB:RUN SUFFIX..: Nanea's first fight: the healer's casts a minute beside the reference's Restoration Shaman, and his interrupts and cooldowns with their second"""
import sys,pickle
D=sys.argv.pop(1); sys.path.insert(0,D+'/r'); from heart import *
R=pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903ix/work/pk/ref.pkl','rb')); a,b=1301.3,1397.6
ref=C.Counter(sp for t,m,sp in R['casts'] if m=='Resto' and a<=t<=b); O=C.Counter(); sec=0
for s in sys.argv[2:]:
    P=party(s); P['end']+=300e3 if not P['na'] else 0; Q=rows(P,['damage','rotation','heal','cooldown'])
    z=[t for t,m,f,ty,d,x,y in Q if f=='damage' and d.get('target_entry')==244889]
    if not z: continue
    e=z[0]
    for t in z:
        if t-e>25: break
        e=t
    sec+=e-z[0]
    for t,m,f,ty,d,x,y in Q:
        if m[:4]=='Kuko' and ty in('cast_verified','cast_unverified') and z[0]<=t<=e: O[d.get('spell')]+=1
print(f'{sec:.0f} s of ours; spell reference/ours a minute'); 
for k in sorted(set(ref)|set(O),key=lambda k:-ref[k]-O[k]/10): print(k,round(ref[k]*60/(b-a),1),round(O[k]*60/sec,1))
