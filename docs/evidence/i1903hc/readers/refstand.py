"""refstand.py refs2.pkl: where each stored reference fights its first gather, whether the patrol 11000504 is fought in it, later or never, and how near its path the fight is."""
import pickle,sys,math,statistics as st,collections as C
R=pickle.load(open(sys.argv[1],'rb'))
P=[(4316.55,-5015.4),(4308.75,-5053.17),(4300.12,-5078),(4300.33,-5094.36),(4296.27,-5114.47),(4299.5,-5130.6)]
def seg(p,a,b):
    t=max(0,min(1,((p[0]-a[0])*(b[0]-a[0])+(p[1]-a[1])*(b[1]-a[1]))/((b[0]-a[0])**2+(b[1]-a[1])**2)));return math.hypot(p[0]-a[0]-t*(b[0]-a[0]),p[1]-a[1]-t*(b[1]-a[1]))
dp=lambda p:min(seg(p,P[i],P[i+1]) for i in range(5))
for x,r in sorted(R.items(),key=lambda i:-i[1]['level']):
    cr=r['creatures']
    # a stored place is (y, x) in yards with the sign dropped: x = second, y = -first
    pos=lambda h:(h[3],-h[2])
    sp=[]
    for c in cr.values():
        if c['entry']==245855:
            h=c['hp'][0] if c['hp'] else None;sp.append((c['first'],(dp(pos(h)) if h and h[2] else -1),pos(h) if h else None))
    sp.sort();on=[s for s in sp if 0<=s[1]<12]
    tank=[p for p,i in r['players'].items() if i['spec'].split('-')[-1] in('Guardian','Brewmaster','Blood','Protection','Vengeance')]
    a=min(c['first'] for c in cr.values())
    G=[]
    for lo in range(int(a),int(a)+90,10):
        q=[(cx,-cy) for t,p,_,_,_,cy,cx in r['casts'] if p in tank and lo<=t<lo+10 and cy]
        n=sum(1 for c in cr.values() if c['first']<lo+10 and (c['dead'] or c['last'])>lo)
        if q:m=(st.median(z[0] for z in q),st.median(z[1] for z in q));G.append('%d:(%.0f,%.0f) %.0fyd n%d'%(lo,*m,dp(m),n))
    print('+%-2d %s 504 %s | %s'%(r['level'],x,'at %.0f s'%on[0][0] if on else 'never' if all(s[1]>=0 for s in sp) else 'no places',' '.join(G)))
