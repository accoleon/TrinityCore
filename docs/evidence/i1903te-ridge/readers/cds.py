"""Major cooldowns of the damage dealers and the tank, seconds from the tank's stand; damage of each in 5 s steps."""
import base,mark,sys,collections as C
CD={107574:'Avatar',227847:'Bladestorm',446035:'Bladestorm',167105:'ColSmash',1269383:'HeroicS',384318:'Roar',384090:'Roar',114050:'Ascend',114051:'Ascend',191634:'Stormkeeper',198067:'FireEl',192249:'StormEl',121471:'ShBlades',185313:'ShDance',280719:'SecretT',49028:'DRW',212283:'SymDeath',462620:'EQ',61882:'EQ',1259101:'Voltaic',443454:'AncSwift',375982:'PrimWave',277925:'Shuriken',382245:'ColdBlood'}
for a in sys.argv[1:]:
    S=base.log(a) if a.isdigit() else [x for x in base.keys(a.split('.')[0]) if x['label']==a.split('.')[1]][0]
    m=mark.marks(S);z=S['from']+m['stand'];print('==',a)
    cs=[c[:3] for c in S['casts']] if a.isdigit() else [(e[0],e[1],e[4].get('spell') or e[4].get('spell_id')) for e in S['ev'] if e[2]=='rotation' and e[3] in('cast',)]
    D=C.defaultdict(C.Counter)
    for r in S['dealt']: D[r[1]][int((r[0]-z)//5)]+=r[5]
    for g in S['members']:
        if S['members'][g][2]=='healer': continue
        print('  ',str(S['members'][g][1])[-9:],[round(D[g][i]/5e6,1) for i in range(0,10)],' '.join(f"{CD[s]}@{t-z:.0f}" for t,q,s in sorted(cs,key=lambda x:x[0]) if q==g and s in CD and -12<t-z<50))
