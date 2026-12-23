from w import *
R=json.load(open('ref.json'))
nm={107574:'Avatar',227847:'Bladestorm',446035:'Bladestorm',228920:'Ravager',167105:'ColSmash',262161:'Warbreaker',12328:'Sweeping',384318:'Roar',376079:'Spear',1719:'Reck',
191634:'Stormkeeper',114050:'Ascend',198067:'FireElem',192249:'StormElem',2825:'Lust',32182:'Hero',80353:'TW',121471:'ShadowBlades',185313:'ShDance',212283:'Symbols',280719:'SecretTech',277925:'Shuriken',384631:'Flag',
49028:'DRW',55233:'VampBl',48792:'IBF',48707:'AMS',51052:'AMZ',383269:'AbomLimb',439843:'ReapMark',46585:'Ghoul',49039:'Lich',
31884:'Wings',216331:'Crusade',375576:'DivToll',31821:'AuraMast',6940:'Sac',498:'DivProt',642:'Bubble',114158:'LH',148039:'BoF',633:'LoH',1022:'BoP',97462:'RallyCry',118038:'DbtS',108271:'Astral',5277:'Evas',31224:'Cloak',119381:'Sweep',192058:'CapTotem',46968:'Shockwave',30283:'x',853:'HoJ',408:'KS',108199:'Goref',108280:'x',198103:'EarthEle',114052:'Asc',1236616:'Potion'}
def line(ev):
    o=C.defaultdict(list)
    for t,s,sp in ev:
        if sp in nm: o[s[:4],nm[sp]].append(round(t))
    return ' '.join(f'{k[0]}.{k[1]}{v}' for k,v in sorted(o.items()))
print('REF',line([x for x in R['casts'] if 0<=x[0]<185]))
for a in sys.argv[1:]:
    s,p,t0,t1=a.split(',');P=next(mj.load(s+'/p',[p]))
    seen=set();ev=[]
    for t,g,f,y,d,_,_ in P['ev']:
        if t>float(t1):break
        if t>=float(t0) and f=='rotation' and y in('cast_verified','cast_unverified','defensive_order','external_cast') or f=='cooldown' and y=='cast' and t>=float(t0):
            sp=int(d.get('spell') or 0)
            if d.get('what')=='refused':continue
            if (g,sp,round(t)) in seen or (g,sp,round(t)-1) in seen: continue
            seen.add((g,sp,round(t)));ev.append((t,P['mem'].get(g,'?'),sp))
    print(a,line(ev))
    P2=P
