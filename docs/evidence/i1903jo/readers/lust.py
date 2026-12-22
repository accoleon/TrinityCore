import sys; sys.path.insert(0,'rd')
from common import *
L={2825,32182,80353,390386,264667,178207,1213,390435}
from names import N
for f in sys.argv[1:]:
    D=pickle.load(open(f,'rb')); D={'ref':D} if 'done' in D else D
    for n,P in D.items():
        c=[(round(x[0],1),x[1],x[2]) for x in P['casts'] if x[2] in L]
        o=[(round(t,1),m,k,{a:b for a,b in d.items() if a in('result','at','why','spell_name','state','route_pull')}) for t,m,k,d in P.get('other',[]) if 'lust' in k or (k=='controller.order' and 'lust' in str(d.get('kind')))]
        a=[(round(x[0],1),x[1],x[2],x[3]) for x in P.get('auras',[]) if x[2] in L|{57724,57723}]
        print(n,c,a[:4],o[:7])
