"""bs.py REF PKL..: Bladestorm 0..45 s: seconds of the casts; Mortal Strikes hit within 5 s after each and their enemies; Executes between the first two and the marks they spent"""
from common import *
def go(P):
    b=[c[0] for c in sorted(P['casts'],key=lambda c:c[0]) if c[1]=='Arms' and c[2] in(227847,446035) and -3<c[0]<45]
    b=[t for i,t in enumerate(b) if not i or t-b[i-1]>1]
    m=[(round(h[0]-t,1),h[5]==SPIRIT) for t in b for h in sorted(P['hits'],key=lambda h:h[0]) if h[1]=='Arms' and h[2]==12294 and 0<=h[0]-t<4.5]
    ex=[h for h in P['hits'] if h[1]=='Arms' and h[2]==260798 and len(b)>1 and b[0]<h[0]<b[1]]
    return b,m,len(ex)
b,m,e=go(pickle.load(open(sys.argv[1],'rb'))); print('ref',[round(x,1) for x in b],m,'executes',e)
for f in sys.argv[2:]:
    G=[];M=[];S=[];E=[]
    for n,P in pickle.load(open(f,'rb')).items():
        b,m,e=go(P); M.append(len(m)/max(1,len(b))); S+=[x[1] for x in m]; E.append(e)
        if len(b)>1: G.append(b[1]-b[0])
    print(f,'gap to the second Bladestorm',sorted(round(x,1) for x in G),'Mortal Strikes a Bladestorm %.1f'%st.mean(M) if 0 else 'Mortal Strikes a Bladestorm %.1f'%(sum(M)/len(M)),'on the Spirit %d of %d'%(sum(S),len(S)),'executes between',sorted(E))
