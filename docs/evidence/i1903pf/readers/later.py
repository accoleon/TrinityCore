# the third Matriarch's pack brought to the first two while these are fought down: the chance of a death by what is left of them (limit of an overlap 0.20)
import replay as R, math
F=R.load('no'); R.health(F); L=R.lib('tree')
def pick(lv,c,at): return min((f for f in F if f['level']==lv and f['group'][-1]==c),key=lambda f:abs(f['at']-at))
def T(e,frac,arr,beside,st=0,lv=24):
    k=R.mult(lv)/R.mult(24); h=R.HP.get(e,25e6)*k; return [h*frac,e,*(x*k for x in R.SEED[e]),arr,float(beside),float(st)]
for name,f in (('ba',pick(24,'5',943)),('bb',pick(24,'6',1017)),('bc',pick(24,'7',998)),('+20 aa',pick(20,'1',644)),('+20 ab',pick(20,'2',729)),('+20 ac',pick(20,'3',676)),('+20 ad',pick(20,'4',657))):
    lv=f['level']; row=[]
    A=[241808,241809,241809]; B=[241808,241874,241874,241809,241809]
    a=[T(e,1,0,0,0,lv) for e in A]; b=[T(e,1,3,0,0,lv) for e in B]; c=[T(e,1,8,0,0,lv) for e in A]
    p=lambda t: '%.2f/tank %.2f'%((lambda x,o:(x,1-math.exp(-o[0])))(*R.project(L,f,t,cut=False)))
    row.append('A '+p(a)); row.append('A+B '+p(a+b)); row.append('A+B+C '+p(a+b+c))
    for left,st in ((1,0),(.9,0),(.8,2),(.7,4),(.6,4),(.45,4),(.3,4),(.15,4),(.6,0),(.45,0),(.45,2)):
        fight=[T(241808,left,0,1,st,lv) for _ in range(2)]+[T(241874,max(left-.1,.05),0,1,0,lv) for _ in range(2)]
        if st==0 and left>.8 : fight+=[T(241809,1-(1-left)*4.8,0,1,0,lv) for _ in range(4)]
        elif st==2: fight+=[T(241809,.1,0,1,0,lv) for _ in range(2)]
        c5=[T(e,1,5,0,0,lv) for e in A]
        row.append(f'left {left} st {st}: '+p(fight+c5))
    print(name,lv,'burst %.1f lust %s'%(f['d']['burst_ready'],f['d']['lust']),' | '.join(row))
