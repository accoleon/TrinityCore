"""bel4.py: own defensives of every logged Holy or Retribution Paladin around the bellow's landings (seconds from the landing), then of ours, with what each order was for."""
import pickle,os,collections as C
L=pickle.load(open('nilogs.pkl','rb')); S={498:'DivineProtection',642:'DivineShield',31821:'AuraMastery',633:'LayOnHands',1022:'BoP',6940:'Sacrifice',432472:'Bulwark/Weapon',432459:'Bulwark',403876:'DivineProtectionRet',184662:'ShieldOfVengeance'}
for a in L:
    for i,s in a['spec'].items():
        if s not in('Holy','Retribution'): continue
        land=[]
        for e in a['taken']:
            if e['abilityGameID']==1235125 and (not land or e['t']-land[-1]>20): land.append(e['t'])
        print('log',s,a['run'],'landings',[round(x) for x in land])
        for e in a['cast']:
            if e['sourceID']==i and e['type']=='cast' and (e['abilityGameID'] in S or 'otion' in a['ab'].get(e['abilityGameID'],'') or 'ealthstone' in a['ab'].get(e['abilityGameID'],'')):
                n=min(land,key=lambda x:abs(x-e['t'])); print('   %7.1f %s  to nearest landing %+.1f'%(e['t'],S.get(e['abilityGameID'],a['ab'].get(e['abilityGameID'])),e['t']-n),'on',a['spec'].get(e.get('targetID')))
        for t in land:
            h=[e for e in a['taken'] if e['targetID']==i and e['abilityGameID']==1235125 and -1<e['t']-t<14]
            print('   landing %.0f'%t,[(round(e['t']-t,1),round((e.get('amount',0)+e.get('absorbed',0))/1e3)) for e in h],'auras',sorted({a['ab'].get(int(x),x) for x in (h[0].get('buffs') or '').strip('.').split('.') if x and any(w in a['ab'].get(int(x),'') for w in('Divine','Aura Mast','Holy Bulw','Blessing of','Devotion','Lay'))}) if h else None)
for d,fs in (('mj',('ba','bb')),('nb',('ba','bb','bc'))):
  for f in sorted(os.listdir(d+'/p')):
    if f[:2] not in fs: continue
    P=pickle.load(open(f'{d}/p/{f}','rb')); h=next(k for k,v in P['mem'].items() if v=='Holy'); hits=[]
    for e in P['ev']:
        if e[2:4]==('damage','taken') and e[4]['spell']==1235125 and (not hits or e[0]-hits[-1]>20): hits.append(e[0])
    if not hits: continue
    print('ours',d,f[:2])
    for e in P['ev']:
        if e[1]==h and e[2:4]==('controller','order') and e[4].get('kind')=='defensive' and e[4].get('state')=='fired' or (e[1]==h and e[2:4]==('controller','order') and e[4].get('kind')=='defensive' and 'fired' in e[4].values()):
            if hits[0]-60<e[0]<hits[-1]+10:
                nx=[x-e[0] for x in hits if x>e[0]-3]; print('   %6.0f'%e[0],'next landing in %.1f'%nx[0] if nx else '',{k:v for k,v in e[4].items() if k in('spell','driver_spell','projected_pct','fight','planned','lead_ms','land_in_ms','ability')})
