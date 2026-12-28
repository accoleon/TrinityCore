# pat.py: the logs' members beside the patrolling Spirit of Hunger (model of the patrol clock SQL) while they leave the second gather
import math,sys
W=[(4166.99,-5071.39,5.261),(4162.13,-5090.81,0),(4161.43,-5116.5,0),(4167.58,-5133.18,0),(4194.32,-5151.53,5.274),(4167.58,-5133.18,0),(4161.43,-5116.5,0),(4162.13,-5090.81,0)]
V=2.5
L=[math.hypot(W[i][0]-W[(i+1)%8][0],W[i][1]-W[(i+1)%8][1]) for i in range(8)]
R=sum(L)/V+sum(w[2] for w in W)
def pos(t,off):
    s=(t-off)%R
    for i in range(8):
        d=L[i]/V
        if s<d:
            a,b=W[i],W[(i+1)%8]; f=s/d; return a[0]+(b[0]-a[0])*f,a[1]+(b[1]-a[1])*f
        s-=d
        n=W[(i+1)%8]
        if s<n[2]: return n[0],n[1]
        s-=n[2]
    return W[0][:2]
if __name__=='__main__':
    print('round',R)
    for t in(117,130,155): print(t,pos(t,4))
