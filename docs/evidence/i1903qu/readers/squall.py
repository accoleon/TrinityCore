import sys,pickle,collections as C
sys.path.insert(0,'/tmp/qu/docs/evidence/i1903qf/readers'); import mj
L=pickle.load(open('/tmp/qu/w/lite.pkl','rb'));S=pickle.load(open('/tmp/qu/w/S.pkl','rb'))
def show(k,e,a0,a1):
    s=L[k];print('==',k,S[k]['lv'])
    for g,(a,b) in sorted(s['life'].items(),key=lambda x:x[1]):
        if a<a1 and b>a0: 
            h=C.Counter(); f=C.Counter()
            for t,c,sp in S[k]['k']:
                if c==g: h[int(t)]+=1
            print(f"  {s['ent'][g]} {g[-10:]} {a:.0f}-{b:.0f} {'dead' if g in s['kill'] else '-'}")
for k in L:
    s=L[k]
    q=[(a,b) for g,(a,b) in s['life'].items() if s['ent'][g]==250478 and g in s['kill']]
    for a,b in q: show(k,250478,a-15,b+5)
