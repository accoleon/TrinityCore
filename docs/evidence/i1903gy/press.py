"""What the Brewmaster presses, seconds from the party's first hit, at what health; Shuffle and Celestial Infusion uptime from there to 29 s (reference) or the stand's 20th second (ours)."""
import pickle,bisect,statistics as st,collections as C
from g import *
N={115203:'Fortifying Brew',1241059:'Celestial Infusion',132578:'Invoke Niuzao',122278:'Dampen Harm',122783:'Diffuse Magic',119582:'Purifying Brew',115399:'Black Ox Brew'}
def up(ev,a,b):
    tot=0;on=None
    for t,w in ev:
        if w in('apply','applybuff'): on=t if on is None else on
        elif w in('remove','removebuff') and on is not None: tot+=max(0,min(b,t)-max(a,on)); on=None
    if on is not None: tot+=max(0,b-max(a,on))
    return round(100*tot/(b-a))
q=pickle.load(open('ref_taken.pkl','rb'))['26582959'];r=pickle.load(open('/tmp/gs/refa.pkl','rb'))['26582959'];tk=q['tk'];t0=r['damage'][0][0]
hp=[(t,100*e['hitPoints']/e['maxHitPoints']) for t,e in q['taken'] if e.get('targetID')==tk and e.get('hitPoints') is not None]
def at(t): i=max(0,bisect.bisect_right(hp,(t,999))-1); return round(hp[i][1])
W=set(N.values())|{"Voracious Heart of Ula'tek","Light's Potential",'Concentrated Silvermoon Health Potion'}
print('26582959 +24',[(round(t-t0,1),n,'%d%%'%at(t-t0)) for t,p,ty,a,n,*_ in r['casts'] if p==tk and ty=='cast' and n in W and -5<t-t0<42])
a=[(t-t0,x) for t,ty,x,ab,s,tg,_ in r['auras'] if ty=='Buffs' and tg==tk and ab==215479]; print('Shuffle 0-29 s',up(a,0,29),'%  Celestial Infusion',up([(t-t0,x) for t,ty,x,ab,s,tg,_ in r['auras'] if ty=='Buffs' and tg==tk and ab==1241059],0,29),'%')
print('stagger pool purified: none in log; ours below (pool of maximum health at each Purifying Brew)')
for q in gathers(1):
    R=q['R'];tk=q['tank'];s=q['t0'];fd=q['deaths'][0][0] if q['deaths'] else 1e9
    e0=min(t for t,g,k,x,y,d in R if k=='pull.engaged' and t>=s-1); reg=[t for t,g,k,x,y,d in R if k=='pull.chain' and d['result']=='regroup' and t>=s][0]
    end=min(reg+24,fd);H=[(t,100*d['hp']/d['max_hp']) for t,g,k,x,y,d in R if g==tk and k=='damage.taken']
    last={};out=[]
    for t,g,k,x,y,d in R:
        if g!=tk or not e0-1<=t<=end: continue
        n=N.get(d.get('spell')) if k in('rotation.cast_verified','cooldown.cast') else d.get('name') if k in('trinket.used','consumable.used') else None
        if n and t-last.get(n,-9)>1.2:
            i=max(0,bisect.bisect_right(H,(t,999))-1); out.append((round(t-e0,1),''.join(w[0] for w in n.split()) if n not in('Celestial Infusion','Invoke Niuzao','Fortifying Brew') else n.split()[-1],round(H[i][1])))
            last[n]=t
    pool=[round(100*d['pool_from']/1465728) for t,g,k,x,y,d in R if g==tk and k=='rotation.cast_verified' and d.get('spell')==119582 and e0<=t<=end]
    au=lambda sp:[(t,d['what']) for t,g,k,x,y,d in R if g==tk and k=='metrics.aura' and d['spell']==sp and t>=e0-6]
    print(q['run'],q['party'],'regroup %.1f'%(reg-e0),out,'pools',pool,'Shuffle %d%%'%up(au(215479),e0,end),'Infusion shield %d%%'%up(au(1241059),e0,end))
