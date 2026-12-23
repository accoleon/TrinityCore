import json
R=json.load(open('ref.json')); a=237.3
W=["Blood","Holy","Arms","Elemental","Subtlety"]
DEF={498:'DivProt',642:'Bubble',633:'LoH',118038:'DbtS',97462:'Rally',108271:'Astral',198103:'EarthEle',31224:'Cloak',5277:'Evasion',1966:'Feint',185311:'Vial',6940:'Sac',1022:'BoP',31821:'AM',20594:'Stonef',1291894:'Vessel',108281:'AG',51052:'AMZ',974:'EShield',462854:'Sky',432459:'Bulwark',5394:'HST',443454:'AncSwift',59752:'x',108270:'SBT',6262:'Healthstone',1234768:'pot',431416:'pot'}
cs=[(r[0]-a,r[1],DEF[r[2]]) for r in R['casts'] if -40<r[0]-a<256 and r[2] in DEF]
last=-99
for r in R['taken']:
    t=r[0]-a
    if 0<t<256 and r[3] in(1234681,1235125) and t-last>20:
        last=t; print(f"+{t:.0f} {r[3]}", ' '.join(f"{q-t:+.0f}{w[:2]}:{n}" for q,w,n in cs if -31<q-t<12))
        for w in W:
            x=[y for y in R['taken'] if y[1]==w and y[3]==r[3] and -.1<y[0]-r[0]<14]
            if not x: print('   ',w,'-'); continue
            mx=x[0][7] or 1
            hp=[(round(y[0]-r[0],1),y[3] if y[3]!=r[3] else 'b',round(100*y[4]/(y[7] or mx)),round(100*y[5]/(y[7] or mx)),round(100*(y[6] or 0)/(y[7] or mx))) for y in R['taken'] if y[1]==w and -6<y[0]-r[0]<12]
            hl=[(round(h[0]-r[0],1),h[1][:2],h[3],round(100*h[4]/mx)) for h in R['heal'] if h[2]==w and -.5<h[0]-r[0]<6 and h[4]>.03*mx]
            print('   ',w[:4],f"mx {mx/1e6:.2f}",'t,spell,took%,abs%,after%',hp)
            if w in('Elemental','Arms','Holy'): print('        heals',hl)
