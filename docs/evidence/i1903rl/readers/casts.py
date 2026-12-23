import pickle,collections as C
N={498:'DivProt',642:'DivShield',6940:'Sac',31821:'AuraMast',97462:'Rally',118038:'DbtS',108271:'Astral',1966:'Feint',31224:'Cloak',5277:'Evasion',198103:'EarthEl',108281:'AncGuid',20594:'Stonefm',432459:'Armam',1295247:'pot',633:'LoH',1022:'BoP',1307577:'trk'}
def tab(name,get):
    for w,ss in (('HP',(498,642,6940,31821,633,1022,20594)),('ARM',(118038,97462,20594)),('ELE',(108271,198103,108281,20594)),('SUB',(1966,31224,5277,20594))):
        print(name,w,' | '.join(f"{N[s]} {' '.join(str(round(t)) for t in get(w,s))}" for s in ss if get(w,s)))
L=pickle.load(open('refn.pkl','rb')); R={'Blood':'DK','Holy':'HP','Arms':'ARM','Elemental':'ELE','Subtlety':'SUB'}
for r in L:
    inv={R[s]:i for i,s in r['spec'].items()}
    tab(f"log{r['lv']} {r['code'][:4]} {(r['b']-r['a'])/1000:.0f}",lambda w,s:[(e['timestamp']-r['a'])/1000 for e in r['ev']['Casts/F'] if e['type']=='cast' and e.get('sourceID')==inv[w] and e['abilityGameID']==s])
O=pickle.load(open('ourrows.pkl','rb'))
for k,ev in O.items():
    if int(k[0][2])<5: continue
    tab(f"{k[0]} {k[2]:.0f}",lambda w,s:sorted([t for t,g,f,ty,x,y,p in ev if g==w and p.get('spell')==s and (ty=='cast_verified' or ty=='order' and p['state']=='landed' and p.get('reason')!='own' and p['kind'] in('defensive','external','group_cooldown'))]))
