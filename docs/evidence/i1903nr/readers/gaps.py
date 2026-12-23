"""gaps.py: seconds between two casts of a button (Judgment with Hammer of Wrath; Holy Shock), both sides; Hammer of Wrath per Avenging Wrath and the seconds of it without the button"""
import pickle,collections as C,statistics as st
import ev,keys
import hp
def show(n,cs,aw,dur):
    for name,S in (('Judgment/Hammer',(275773,1241413)),('Holy Shock',(20473,)),('Avenging Wrath',(31884,))):
        t=[a for a,s in cs if s in S]; d=sorted(b-a for a,b in zip(t,t[1:])); 
        if d: print(f"{n:7} {name:16} n {len(t):4} gaps: least five {[round(x,1) for x in d[:5]]} deciles {[round(x,1) for x in st.quantiles(d,n=10)] if len(d)>9 else ''}")
    h=[sum(1 for t,s in cs if s==1241413 and a<=t<=a+dur+.5) for a in aw]; j=[sum(1 for t,s in cs if s==20473 and a<=t<=a+dur) for a in aw]
    first=[next((round(t-a,1) for t,s in cs if s==1241413 and a<=t<=a+dur),None) for a in aw]
    print(f"{n:7} Avenging Wrath {len(aw)}: Hammer of Wrath each {h} mean {sum(h)/max(1,len(aw)):.2f}, first after {first}, Holy Shock in it {sum(j)/max(1,len(aw)):.1f}")
L=pickle.load(open('log.pkl','rb'))
cs=[(e['t'],e['abilityGameID']) for e in sorted(L['Casts'],key=lambda e:e['t']) if e['sourceID']==8 and e['type']=='cast']
aw=[(b['t'],b['type']) for b in L['Buffs'] if b['abilityGameID']==31884]; print('log durations',[round(z[0]-a[0],1) for a,z in zip(aw[::2],aw[1::2])][:8])
show('log',cs,[t for t,y in aw if y=='applybuff'],aw[1][0]-aw[0][0])
for P in ev.load():
    o=keys.build(P); g=P['g']; c=[(e[0],e[4]['spell']) for e in P['ev'] if e[1]==g and e[2]=='rotation' and e[3] in('cast_verified','cast_unverified') and e[0]<=o['end']]
    A=[(e[0],e[4]['what'],e[4].get('max_duration_ms')) for e in P['ev'] if e[1]==g and e[2]=='metrics' and e[3]=='aura' and e[4]['spell']==31884]
    print(P['s'],A[:1]); show(P['s'],c,[t for t,s in c if s==31884],A[0][2]/1000 if A and A[0][2] else 25)
