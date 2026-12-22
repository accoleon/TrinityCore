import pickle,math
from collections import Counter,defaultdict
R=pickle.load(open('fr2.pkl','rb'));w=lambda a:(a+math.pi)%(2*math.pi)-math.pi
av=('dodge','parry')
for sp in ('Monk-Brewmaster','Druid-Guardian','DeathKnight-Blood'):
    for nm,cond in (('moving>5',lambda v:v is not None and v>5),('2-5',lambda v:v is not None and 2<v<=5),('still<2',lambda v:v is not None and v<=2)):
        for side in('front','side','behind','?'):
            c=Counter()
            for x,s,t,v,f,b,h in R:
                if s!=sp or not cond(v): continue
                if b is None or f is None: k='?'
                else:
                    a=abs(math.degrees(w(b+f)));k='front' if a<70 else 'behind' if a>110 else 'side'
                if k==side: c[h]+=1
            n=sum(c.values())
            if n: print(sp,nm,side,n,'avoided %.0f%%'%(100*(c['dodge']+c['parry'])/n),dict(c))
# finer angle
for sp in ('Monk-Brewmaster','Druid-Guardian','DeathKnight-Blood'):
    d=defaultdict(Counter)
    for x,s,t,v,f,b,h in R:
        if s==sp and b is not None and f is not None and v is not None and v<=2: d[int(abs(math.degrees(w(b+f)))//20)*20][h in av]+=1
    print(sp,{k:'%.0f%% of %d'%(100*c[True]/(c[True]+c[False]),c[True]+c[False]) for k,c in sorted(d.items())})
# draw only, per 6 tanks: swings per second and landed share
for x in dict.fromkeys(r[0] for r in R):
    q=[r for r in R if r[0]==x and 0<=r[2]<20 and r[3] is not None and r[3]>5];print(x,'swings while moving in first 20 s',len(q),Counter(r[6] for r in q))
