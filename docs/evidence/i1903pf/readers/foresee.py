# what enrage_surge_ms(200) answers at the recorded Vampiric Bloods: Yearlings' life by their recorded health over the party's damage a creature
import replay as R
F=R.load('no'); R.health(F)
for name,c,at,casts in(('ba','5',943,(965.3,994.4)),('bb','6',1026,(1043.1,)),('bc','7',998,(1018.1,)),('bc','7',1033,(1037,))):
    f=min((f for f in F if f['level']==24 and f['group'][-1]==c),key=lambda f:abs(f['at']-at)); d=f['d']
    for t in casts:
        s=t-f['at']; L=[l for l in f['life'].values() if l[0]<=s<l[1]]; n=len(L); per=d['d1']*n**(d['aoe_exp'])/max(n,1) if n else 0
        ys=[l for l in L if l[2]==241809]; ms=[l for l in L if l[2]==241808]
        print(name,t,'enemies',n,'yearlings',len(ys),'matriarchs',len(ms),'a creature %.2fM/s'%(per/1e6),'life of a full yearling %.1f s'%(R.HP[241809]/max(per,1)),'real deaths in s',sorted(round(l[1]-s,1) for l in ys), {k:round(v,3) for k,v in d.items() if isinstance(v,float)} if t in(965.3,1018.1) else '')
