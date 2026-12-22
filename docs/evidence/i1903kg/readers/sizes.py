"""sizes.py REF PKL..: per member: buffs that move the opening: potion stacks, incense, versatility at the hit (white swings), mean over 0..31 s; Between the Eyes casts; Execute casts; Slayer's Strike share on the Spirit"""
from common import *
import statistics as st
R=pickle.load(open(sys.argv[1],'rb'))
def ss(P):
    k=next((x[6] for x in sorted(P['hits'],key=lambda x:x[0]) if x[5]==SPIRIT and x[0]>-15),None)
    s=[x for x in P['hits'] if x[2]==445579 and -2<=x[0]<31]; return len(s),sum(x[6]==k for x in s)
def cnt(P,m,s,a=0,b=31): return sum(c[1]==m and c[2]==s and a<=c[0]<b for c in P['casts'])
def cc(P): 
    f=lambda m,l:sum(cnt(P,m,s) for s in l)
    return dict(BtE=f('Outlaw',[315341]),KS=f('Outlaw',[51690]),Dispatch=f('Outlaw',[2098]),Execute=f('Arms',[163201,281000]),Cleave=f('Arms',[845]),MS=f('Arms',[12294]),OP=f('Arms',[7384]),FB=f('Feral',[22568]),Ravage=f('Feral',[441585]),TP=f('tank',[100780]),KSm=f('tank',[121253]))
print('ref SS all/on Spirit',ss(R),cc(R))
for f in sys.argv[2:]:
    O=pickle.load(open(f,'rb')); a=[ss(P) for P in O.values()]
    print(f,'SS',round(st.mean(x[0] for x in a),1),round(st.mean(x[1] for x in a),1),{k:round(st.mean(cc(P)[k] for P in O.values()),1) for k in cc(R)})
    for m in('tank','Arms','Outlaw','Feral'):
        v=[[d['vers_pct'] for t,mm,d in P['white'] if mm==m and 'vers_pct' in d and 0<=t<31] for P in O.values()]
        ap=[[d['ap'] for t,mm,d in P['white'] if mm==m and 'ap' in d and 0<=t<31] for P in O.values()]
        print('   ',m,'versatility',round(st.mean(st.mean(x) for x in v if x),1),'attack power',round(st.mean(st.mean(x) for x in ap if x)))
