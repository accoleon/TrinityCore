import json,pickle,math,bisect,collections as C
W='/home/accoleon/wowmidnight-runtime/evidence/i1903-tempo/work/j/'
D=pickle.load(open('/tmp/ref2.pkl','rb'))
P=[(4423.1,-5575.2,6.3,5.2,1),(4402.7,-5531.5,4.1,4.4,2),(4423.1,-5506.5,9.4,9.2,3),(4517.7,-5538.7,11.7,9.0,4),(4499.0,-5533.3,10.4,14.8,4),(4523.4,-5498.2,9.6,9.2,4),(4533.6,-5515.9,7.1,12.1,4),(4456.5,-5457.8,8.3,7.3,5),(4467.9,-5394.1,5.3,4.9,6),(4488.1,-5344.6,3.6,3.5,7),(4539.8,-5375.1,16.9,6.5,8)]
def inn(x,y,m=0): return next((p[4] for p in P if ((x-p[0])/(p[2]-m))**2+((y-p[1])/(p[3]-m))**2<=1),0)
def near(x,y): return min((math.hypot(max(0,abs(x-p[0])-0),max(0,y-p[1] if y>p[1] else p[1]-y))-(p[2]+p[3])/2,p[4]) for p in P)
tot=C.Counter();S=[];U=[]
for r in D:
    o=json.load(open(W+r+'.json')); sh=C.defaultdict(list); wi=C.defaultdict(list)
    for a,b,w,s in D[r]['iv']: (sh if s==1233904 else wi)[w].append((a,b)) if s!=1309964 else None
    for s,v in o['pos'].items():
        for t,x,y in v:
            if not(x>=4369 and y<-5290 and y>-5640 and 550<t<1000): continue
            f=any(a<=t<=b for a,b in sh[s]); e=inn(x,y)
            tot[(f,bool(e))]+=1
            (S if f else U).append((r,t,s,x,y,e))
    print(r,'sheltered ivs',[(round(a),round(b),w[:4]) for w in sh for a,b in sorted(sh[w])][:40])
print(tot)
# sheltered samples outside ellipses, binned
c=C.Counter((round(q[3]/4)*4,round(q[4]/4)*4) for q in S if not q[5]); print('sheltered, outside ellipse',c.most_common(70))
c=C.Counter((round(q[3]/4)*4,round(q[4]/4)*4) for q in U if q[5]); print('unsheltered, inside ellipse',c.most_common(40))
pickle.dump((S,U),open('/tmp/su.pkl','wb'))
