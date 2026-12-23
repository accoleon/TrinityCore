"""recharge.py: least and lower-decile seconds between two Judgments by the Holy Shocks cast between them, in and out of Avenging Wrath, both sides"""
import pickle,collections as C,statistics as st
import ev,keys
def tab(n,cs,aw):
    j=[t for t,s in cs if s in(275773,1241413)]; hs=[t for t,s in cs if s==20473]; T=C.defaultdict(list)
    for a,b in zip(j,j[1:]): T['AW' if any(x<=a and b<=x+18 for x in aw) else 'mixed' if any(x-1<=b and a<=x+18 for x in aw) else 'out',sum(a<=t<=b for t in hs)].append(b-a)
    for k in sorted(T): print(n,k,len(T[k]),'least',[round(x,1) for x in sorted(T[k])[:6]],'median',round(st.median(T[k]),1))
L=pickle.load(open('log.pkl','rb'))
cs=[(e['t'],e['abilityGameID']) for e in sorted(L['Casts'],key=lambda e:e['t']) if e['sourceID']==8 and e['type']=='cast']
tab('log',cs,[b['t'] for b in L['Buffs'] if b['abilityGameID']==31884 and b['type']=='applybuff'])
A=[]
for P in ev.load():
    if P['s'] in('aa','ba'):
        g=P['g']; c=[(e[0]-(e[4].get('read_ms') or 0)/1000,e[4]['spell']) for e in P['ev'] if e[1]==g and e[2]=='rotation' and e[3] in('cast_verified','cast_unverified')]; c.sort()
        tab(P['s'],c,[t for t,s in c if s==31884])
