"""cover of every Echoing Maul hit and Onslaught (sum of three) by member: logs and our +24 keys"""
import pickle,collections as C,sys,json,sqlite3,re,statistics as st
COV={498:'DivProt',642:'DivShield',6940:'Sac',31821:'AuraMast',317929:'AuraMast',97463:'Rally',97462:'Rally',51052:'AMZ',145629:'AMZ',48707:'AMS',118038:'DbtS',108271:'Astral',5277:'Evasion',1966:'Feint',31224:'Cloak',65116:'Stonefm',55233:'VBlood',48792:'IBF',81256:'DRW',49039:'Lichb',194679:'RuneTap',432607:'Bulwark',148039:'BarrFaith',190456:'IgnPain',45182:'Cheat',98007:'SLT',325174:'SLT',207498:'AncProt',157128:'SavedLight',77535:'BloodSh',1022:'BoP',201633:'EarthenW',465:'DevAura',974:'EarthSh',1277443:'1277443',1307578:'1307578',207203:'FrostSh',1295247:'pot',386208:'DefStance',197690:'DefStance',1287770:'1287770',432502:'SacWeap',11426:'',210391:'',378081:''}
R={'Blood':'DK','Holy':'HP','Arms':'ARM','Elemental':'ELE','Subtlety':'SUB'}
rows=[]  # src, fight t, member, spell, took%, abs%, before%, covers, absorbs{}
L=pickle.load(open('refn.pkl','rb'))
for r in L:
    a=r['a']; ab=C.defaultdict(C.Counter); rr=f"{r['lv']}{r['code'][:4]}"
    for e in r['ev']['Healing/F']:
        if e['type']=='absorbed' and e.get('targetID') in r['spec']: ab[e['timestamp']//60,e['targetID'],e.get('extraAbilityGameID')][e['abilityGameID']]+=e['amount']
    for e in r['ev']['DamageTaken/F']:
        if e['type']!='damage' or e.get('targetID') not in r['spec'] or e['abilityGameID'] not in (1242887,1297793,1243408,1255577,1297797): continue
        m=e.get('maxHitPoints') or 0; b=[int(x) for x in (e.get('buffs') or '').split('.') if x]
        k=e['timestamp']//60; x=C.Counter()
        for q in (k-1,k,k+1): x+=ab.pop((q,e['targetID'],e['abilityGameID']),C.Counter())
        rows.append((rr,(e['timestamp']-a)/1000,R[r['spec'][e['targetID']]],e['abilityGameID'],e.get('amount',0),e.get('absorbed') or 0,m,(e.get('hitPoints') or 0),b,dict(x),bool(e.get('overkill')),bool(e.get('tick'))))
pickle.dump(rows,open('logrows.pkl','wb'))
if __name__=='__main__':
    M=[r for r in rows if r[3]==1242887]
    print('log maul hits',len(M),'members',C.Counter(r[2] for r in M))
    un=C.Counter()
    for w in ('HP','ARM','ELE','SUB','DK'):
        q=[r for r in M if r[2]==w and r[6]]
        if not q: continue
        print(w,len(q),'took% med',round(st.median(100*r[4]/r[6] for r in q)),'max',round(max(100*r[4]/r[6] for r in q)),'abs% med',round(st.median(100*r[5]/r[6] for r in q)),'after% min',round(min(100*r[7]/r[6] for r in q)),'none>=5% abs and no cover:')
        cv=C.Counter(); abx=C.defaultdict(list)
        for r in q:
            for i in set(r[8]):
                if i in COV and COV[i]: cv[COV[i]]+=1
            for s,v in r[9].items(): abx[s].append(100*v/r[6])
        print('   covers up',{k:v for k,v in cv.most_common()})
        print('   absorbs',{s:(len(v),round(st.median(v))) for s,v in sorted(abx.items(),key=lambda kv:-sum(kv[1]))[:9]})
    print('unknown buffs common',C.Counter(i for r in M for i in set(r[8]) if i not in COV).most_common(50))
    print('slashes',[(r[0],round(r[1]),r[2],round(100*r[4]/(r[6] or 1)),round(100*r[5]/(r[6] or 1)),r[11]) for r in rows if r[3]==1255577])
