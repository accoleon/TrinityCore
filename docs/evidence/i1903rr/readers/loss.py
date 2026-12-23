"""loss.py KEY A B BA BB: damage a member does below its mean of BA..BB, second by second in A..B, by what the member did that second"""
import pickle,json,lib,math,bisect,sys,collections as C
k,A,B,b0,b1=sys.argv[1],*map(int,sys.argv[2:6]); S=lib.load('S.pkl'); s=S['rg'+k]
P=pickle.load(open(f'/tmp/i1903rm/rg/{k}.pkl','rb')); mem=P['mem']; ev=P['ev']
begins=[e[0] for e in ev if e[2]=='pull' and e[3]=='chain' and e[4].get('result')=='begin']; stands=[e[0] for e in ev if e[2]=='pull' and e[3]=='chain' and e[4].get('result')=='stand']
walk=[(b,next((x for x in stands if x>b),b)) for b in begins]
def at(q,t):
    v=s.s['pos'][q]; i=bisect.bisect([x[0] for x in v],t)-1; return v[max(0,i)][1:]
tot=C.Counter()
for m in('Blood','Arms','Subtlety','Elemental','Holy'):
    base=sum(s.dmg[m].get(i,0) for i in range(b0,b1))/(b1-b0); L=C.Counter(); N=C.Counter()
    leave=[]; on=None
    for e in ev:
        if mem.get(e[1])==m and e[2]=='avoid' and e[3]=='hazard':
            w=e[4]['what']
            if w in('ground','escape_again') and on is None: on=e[0]
            elif w in('clear',) and on is not None: leave.append((on,e[0])); on=None
            elif w in('walk_round','walk_hold','walk_cross'): leave.append((e[0],e[0]+1))
    dead=[(e[0],next((x[0] for x in ev if x[0]>e[0] and x[1]==e[1] and x[2]=='death' and x[3] in('revived','released','resurrected')),1e9)) for e in ev if e[2]=='death' and e[3]=='died' and mem.get(e[1])==m]
    casts=C.Counter(int(e[0]) for e in ev if mem.get(e[1])==m and e[2]=='rotation' and e[3] in('cast_verified','cast_unverified'))
    ref=C.defaultdict(list)
    for t in range(A,B):
        less=(base-s.dmg[m].get(t,0))/1e6; mid=t+.5; d=math.dist(at(m,mid),at('Blood',mid)); ranged=m in('Elemental',)
        w=any(b<=mid<=x+1 for b,x in walk)
        if any(a<=mid<=b for a,b in dead): c='dead'
        elif any(a<t+1 and b>t for a,b in leave): c='leaving or walking round pools'
        elif w: c='tank on the way to the next pack'
        elif m!='Blood' and d>(28 if ranged else 9): c='out of reach of the pack'
        elif not any(casts[x] for x in(t-1,t,t+1)): c='in reach, no cast for 3 s'
        else: c='in reach and casting'
        L[c]+=less; N[c]+=1; tot[c]+=less
    print('%-9s mean before %.2fM/s, now %.2fM/s |'%(m,base/1e6,sum(s.dmg[m].get(t,0) for t in range(A,B))/(B-A)/1e6),'; '.join('%s %.1fM (%d s)'%(c,v,N[c]) for c,v in L.most_common()))
n=sum(tot.values()); print('party',' ; '.join('%s %.0f %%'%(c,100*v/n) for c,v in tot.most_common()),'of %.0fM'%n)
