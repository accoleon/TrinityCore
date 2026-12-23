import sys,collections as C,json;sys.path.insert(0,'readers')
from mj import load
N={20473:'Shock',275773:'Judg',19750:'Flash',82326:'HLight',85673:'WoG',85222:'LoD',4987:'CLEANSE',633:'LoH',642:'DS',498:'DP',403876:'DP',6940:'BoSac',1022:'BoP',31821:'AM',31884:'AW',53600:'SotR',35395:'CS',375576:'DivToll',114165:'HPrism',432459:'HolyArm',24275:'HoW',26573:'Cons',20271:'Judg',190784:'Steed',20594:'Stone'}
def cases():
    yield 'po','ba',955.7;yield 'po','ba',1150.0;yield 'po','bb',700.2;yield 'po','bc',912.6;yield 'po','bc',1197.3;yield 'no','bd',797.8
for d,s,t in cases():
    P=next(load('../../i1903qc/work/'+d,[s])); m=P['mem']; g=[k for k,v in m.items() if v=='Holy'][0]
    print('=====',d,s,t)
    X=[]
    for e in P['ev']:
        if not t-13<=e[0]<=t+.05: continue
        q=e[4]
        if e[2:4]==('damage','taken') and (q['health_removed'] or q['absorbed']) and (e[1]==g): X.append((e[0],'   HIT %s %.0f%% -> %.0f%%'%(q['spell'],100*(q['damage']+q['absorbed'])/q['max_hp'],100*q['hp']/q['max_hp'])))
        elif e[2:4]==('damage','taken') and q['spell']==1234734: X.append((e[0],'       (%s thrown -> %.0f%%)'%(m[e[1]][:4],100*q['hp']/q['max_hp'])))
        elif e[1]==g and e[2]=='rotation' and e[3] in('cast_verified','cast_unverified','dispel_cast','external_order','defensive_order','heal_cast'): X.append((e[0]-(q.get('read_ms') or 0)/1000,'CAST %s %s -> %s %s'%(e[3],N.get(q['spell'],q['spell']),str(q.get('target',''))[:5],str(q.get('hp_from',''))[:8])))
        elif e[1]==g and e[2]=='heal' and e[3]=='done' and q['effective']>30000: X.append((e[0],'     heals %s +%.0f%% %s'%(N.get(q['spell'],q['spell']),100*q['effective']/q['target_max_hp'],q.get('target','')[:4])))
        elif e[2]=='controller' and e[3]=='defensive_hit' and q['member'].startswith('Brae'): X.append((e[0],'  D none=%s why=%s state=%s/%s sp=%s'%(q['no_defensive'],q['none_why'],q['order_state'],q['order_reason'],q['spell'])))
    for a,b in sorted(X): print('%6.2f %s'%(a-t,b))
