"""The Hoardmonger's first two piles with the guide's tank spots: where the boss stops (melee reach from the tank, straight walk) from each place it can come from, and the pile it takes there."""
import math
PILE={'bone':(4266.37,-5266.61),'meat':(4267.3,-5214.06),'mushroom':(4212.34,-5235.69)}
SLAM=(4246.5,-5240.9); HOME=(4242.4,-5250.65); BONE=(4261.8,-5261.9)
def follow(b,t,r):
    d=math.dist(b,t); k=max(0,d-r)/d; return (b[0]+(t[0]-b[0])*k,b[1]+(t[1]-b[1])*k)
def pick(p,used=()):
    d=sorted((math.dist(p,q),n) for n,q in PILE.items() if n not in used); return d[0][1],d[1][0]-d[0][0]
if __name__=='__main__':
    for what,spots,starts,used in (('first pile, 100-90%',((4253,-5249),(4256,-5252)),(('home',HOME),('slam spot',SLAM),('north',(4256,-5236)),('east',(4264,-5248))),()),('second pile, 90-70%',((4258,-5237),(4260,-5235)),(('Bone Pile',BONE),('slam spot',SLAM),('first spot',(4249.4,-5244.5))),('bone',))):
        for t in spots:
            for r in (4.0,5.8,7.6): print(what,'tank',t,'reach',r,'; '.join('from %s (%.1f,%.1f) %s by %.1f yd'%(n,*follow(b,t,r),*pick(follow(b,t,r),used)) for n,b in starts))
    print('at the slam spot itself: first',pick(SLAM),'second',pick(SLAM,('bone',)))
    for t in ((4253,-5249),(4258,-5237)): print('tank',t,'%.1f yd from the slam spot'%math.dist(t,SLAM))
