import pickle,collections as C
tot=C.defaultdict(list)
DEF={118038:'DieBySword',97462:'Rally',108271:'AstralShift',198103:'EarthEle',5277:'Evasion',31224:'Cloak',1966:'Feint',185311:'CrimVial',6940:'BoSac',1022:'BoProt',633:'LoH',31821:'AuraMastery',642:'DivShield',498:'DivProt',51052:'AMZ',48707:'AMS',204018:'Spellward',108280:'HealTide',12975:'x',190456:'IgnorePain',23920:'Reflect',20594:'Stoneform',184364:'ER',403876:'DivProt'}
for d in('qr','qz'):
  for k in 'aa ab ac ad ba bb bc bd'.split():
    P=pickle.load(open(f"{d}/{k}.pkl","rb")); m=P['mem']; dm=C.Counter(); hl=C.Counter(); oh=0; c=[]; tk=0; cur={}
    for t,g,f,y,p,x,z in P['ev']:
        if t>45: break
        n=m.get(g,'-')[:4]
        if f=='damage' and y=='taken' and n!='-' and p.get('max_hp') and t>18:
            pc=100*p['damage']/p['max_hp']
            if n=='Bloo': tk+=pc
            else: dm[n]+=pc
        if f=='heal' and y=='done' and n=='Holy' and t>18: hl['eff']+=p.get('effective',p.get('amount',0)) or 0; hl['n']+=1
        if f=='rotation' and y=='cast_verified':
            s=p.get('spell'); 
            if s in DEF and DEF[s]: c.append(f"{n}:{DEF[s]}@{t:.0f}")
    print(d,k,'taken 18-45 % of health',{a:round(b) for a,b in dm.items()},'sum',round(sum(dm.values())),'tank',round(tk),'holy heals',hl['n'],round(hl['eff']/1e6,1),'M |',' '.join(c)); tot[d,k[0]].append((sum(dm.values()),hl['eff']/1e6,tk))
for a,v in tot.items(): print(a,[round(sum(q)/4,1) for q in zip(*v)])
P=pickle.load(open("qz/aa.pkl","rb")); print([ (e[2],e[3],e[4]) for e in P['ev'] if e[2]=='heal' and e[3]=='done'][3])
