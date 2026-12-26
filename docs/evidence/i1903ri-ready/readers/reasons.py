"""reasons.py DEATHS.json: of the deaths of ready.py, those with an external or an own emergency ability that truly stood ready, sorted by why it was not cast.
A Lay on Hands that the paladin casts as 471195 is taken as recovering for 252 s from its last cast: the death row of an older build reads its button alone."""
import json,sqlite3,sys,collections as C,os
W='/home/accoleon/wowmidnight-runtime/evidence/i1903ri-ready/work/'; R=json.load(open(sys.argv[1])); con={}
OWN={642:'Divine Shield',45438:'Ice Block',31224:'Cloak of Shadows',61336:'Survival Instincts',22812:'Barkskin',102558:'Incarnation',50334:'Berserk',118038:'Die by the Sword',5277:'Evasion',104773:'Unending Resolve',19236:'Desperate Prayer',498:'Divine Protection',115203:'Fortifying Brew',48792:'Icebound Fortitude',235450:'Prismatic Barrier',1966:'Feint'}
EXT={633:'Lay on Hands',6940:'Blessing of Sacrifice',1022:'Blessing of Protection',47788:'Guardian Spirit'}
T=C.Counter(); L=C.defaultdict(list); false=0
for r in R:
    d=con.setdefault(r['tag'],sqlite3.connect(f"file:{W}{r['tag']}.sqlite?mode=ro",uri=True))
    st=d.execute('select started_ms from keystone_run where run_id=? and id=?',(r['run'],r['key'])).fetchone()[0]; at=st+r['s']*1000
    ex=set(r['ext'])&set(EXT)
    if r['tank']: ex-={1022}
    if 633 in ex:
        last=d.execute("select max(t) from heal_done where run_id=? and instance_id=? and spell=471195 and t<=?",(r['run'],r['inst'],at)).fetchone()[0]
        if last and at-last<252000: ex.discard(633); false+=1
    own=set(r['own'])&set(OWN); w=[q['why'] for u,ty,q in r['ev'] if ty=='external_wait']; od=[q for u,ty,q in r['ev'] if ty=='order' and q['kind']=='external']
    los=[q for u,ty,q in r['ev'] if ty=='cast_refused' and 'LINE' in str(q.get('result')) ]; hp=r['hp']
    let=False
    if ex and not r['hdead']:
        if r['dist']>100: why='healer raised at the entrance'
        elif r['dist']>40: why='out of range'
        elif los: why='no line of sight'
        elif any(q['state']=='refused' and q['reason']=='busy' for q in od): why='ordered, not cast in 1.5 s (a running cast), refused busy'
        elif hp[1]>=60 and hp[2]>=60: why='one blow from 60 percent and more'
        elif 'caster_busy' in w: why='left: healer held another order'
        elif 'own_defensive' in w: why='left to the own defensive'
        elif 'heal' in w: why='left to a heal'
        elif not od and not w: why='never seen as dying'
        else: why='other: '+str([(q['state'],q['reason']) for q in od][-2:]+w[-2:])
        T['external',why]+=1; L['external',why].append((r,ex))
    if own:
        dr=[q for u,ty,q in r['ev'] if ty=='order' and q['kind']=='defensive' and q['spell'] in own]; hold=[q for u,ty,q in r['ev'] if ty=='defensive_hold']
        if hp[1]>=60 and hp[2]>=60: why='one blow from 60 percent and more'
        elif any(q['reason']=='unknown' for q in dr): why='ordered, the bot answered no order'
        elif r['ndead']==4: why='last of the party'
        elif any(q['state']=='refused' for q in dr): why='ordered, refused '+[q['reason'] for q in dr if q['state']=='refused'][-1]
        elif hold and hold[-1].get('open') is False: why='held: '+hold[-1]['why']
        else: why='not ordered, not held'
        T['own',why]+=1; L['own',why].append((r,own))
print('deaths',len(R),'; Lay on Hands listed ready and not ready:',false)
for (k,w),n in sorted(T.items(),key=lambda x:(x[0][0],-x[1])):
    print(f'\n| {k} | {w} | {n} |')
    for r,s in L[k,w]: print(f"    {r['tag']} i{r['inst']} {r['route'][-8:]} {r['s']:.1f} {r['m']}/{r['spec']}{'T' if r['tank'] else ''} by {r['killer']} {r['spell']} {r['hit']:.0f}% hp {'/'.join('%.0f'%x for x in r['hp'])} under 40 for {r['low']/1000:.1f} s, healer {'dead' if r['hdead'] else '%.0f yd'%r['dist']}, {r['ndead']} dead: {[ (EXT|OWN)[x] for x in s]}")
