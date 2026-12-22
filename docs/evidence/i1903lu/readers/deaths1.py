import sys; from norm import *
F,Z,EF,SP=1238725,1238439,245567,245855
for tag in sys.argv[1:]:
    K=C.Counter();K1=C.Counter();n=0
    for r in ours(tag):
        pre=[]; last=-99
        for t,g,s in r['D']:
            first=t-last>30; last=t; K[s]+=1; n+=1
            if first: K1[s]+=1
    print(tag,n,K.most_common(8),'\n first',sum(K1.values()),K1.most_common(8))
