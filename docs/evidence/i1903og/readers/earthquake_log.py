import importlib.util,importlib.machinery,sys,collections as C,statistics as S
W='/home/accoleon/wowmidnight/'; sys.path[:0]=[W+'tools/lib',W+'tools/mplus-compare']
sys.argv=['x']; l=importlib.machinery.SourceFileLoader('mc',W+'tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); mc=importlib.util.module_from_spec(s); sys.modules['mc']=mc; l.exec_module(mc)
for rid in ('22537757','22980036','26968381','27681167'):
    r=mc.resolve_ref(rid,mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')); pl=r.players(); act,ab=r.master()
    g=next(x for x,p in pl.items() if p['spec']=='Shaman-Elemental'); dd=[e for e in r.events('DamageDone','Friendlies',check=False) if e['sourceID']==g and e['abilityGameID']==77478 and e['type']=='damage' and e.get('unmitigatedAmount')]
    print(rid,'hits',len(dd),'crit',sum(e.get('hitType')==2 for e in dd),'non-crit k',C.Counter(round(e['unmitigatedAmount']/2000)*2 for e in dd if e.get('hitType')!=2).most_common(8),'keys',sorted(dd[0]))
    have=C.defaultdict(list)
    for e in dd:
        if e.get('hitType')!=2 and e.get('buffs'):
            for b in set(e['buffs'].strip('.').split('.')): have[b].append(e['unmitigatedAmount'])
    allm=S.median(e['unmitigatedAmount'] for e in dd if e.get('hitType')!=2)
    nm=lambda q:(lambda v:v.get('name') if isinstance(v,dict) else v)(ab.get(q))
    for b,v in sorted(have.items(),key=lambda x:-S.median(x[1]))[:7]:
        w=[e['unmitigatedAmount'] for e in dd if e.get('hitType')!=2 and b not in (e.get('buffs') or '').split('.')]
        if len(v)>20 and len(w)>20: print('   ',b,nm(int(b)),len(v),round(S.median(v)),'without',round(S.median(w)))
    c=[e for e in r.events('Casts','Friendlies',check=False) if e['sourceID']==g and e['type']=='cast']; print('   casts',C.Counter(nm(e['abilityGameID']) for e in c).most_common(14))
    crit=[e['unmitigatedAmount'] for e in dd if e.get('hitType')==2]; print('   crit median',S.median(crit),'non-crit median',allm,'ratio %.2f'%(S.median(crit)/allm))
    f=lambda c:S.median(e['amount']+(e.get('absorb') or 0) for e in dd if (e.get('hitType')==2)==c); print('   as dealt: crit %.0f non-crit %.0f ratio %.2f'%(f(True),f(False),f(True)/f(False)))
