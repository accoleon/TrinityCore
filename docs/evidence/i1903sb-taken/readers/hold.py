"""hold.py: melee swings that members other than the tank took from the drawn creatures to second 100, by creature: the log and the keys."""
import pickle,collections as C
X=pickle.load(open('ext.pkl','rb'))
def row(x):
    c=C.Counter();m=C.Counter();t0=C.Counter()
    for t,w,sp,so,a,ab,*_ in x['taken']:
        if t<100 and sp=='Melee' and w!='Tank': c[w]+=1; m[w]+=a+ab; t0[so]+=1
    tank=sum(1 for t,w,sp,*_ in x['taken'] if t<100 and sp=='Melee' and w=='Tank')
    return f"{x['side'][:4]} {x['name'][:10]:10} dead {len(x['dead'])} tank {tank:3} others {dict(c)} dmg M {({k:round(v/1e6,2) for k,v in m.items()})} {dict(t0.most_common(4))}"
for x in X: print(row(x))
