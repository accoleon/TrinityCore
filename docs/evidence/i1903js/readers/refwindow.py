"""refwindow.py: the reference's dealers in Nanea's fight: casts by second and self buffs"""
import pickle,collections as C
R=pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903ix/work/pk/ref.pkl','rb')); a,b=1301.3,1397.6
for w in ('Arms','Outlaw','Feral','Resto','Brew'):
    print(w,' '.join(f"{t-a:.0f}:{sp}" for t,m,sp in R['casts'] if m==w and a-6<=t<=b)[:1500])
