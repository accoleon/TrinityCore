"""logs.py RUN...: every external, heal to full and tank emergency cooldown in the logged keys: target, its health at the press and 1, 2 and 4 s before, what struck in the 3 s before and after,
the time since it stood over 70 percent; presses a minute; the deaths with a paladin's or shaman's external ready. usage: uv run --with click python3 logs.py RUN..."""
import sys,json,collections as C,statistics as S,importlib.machinery,importlib.util,bisect
W='/home/accoleon/wowmidnight/'; sys.path[:0]=[W+'tools/lib',W+'tools/mplus-compare']
l=importlib.machinery.SourceFileLoader('mc',W+'tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); M=importlib.util.module_from_spec(s); sys.modules['mc']=M; l.exec_module(M)
cache=M.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')
EX={633:'Lay on Hands',471195:'Lay on Hands',6940:'Blessing of Sacrifice',1022:'Blessing of Protection',204018:'Blessing of Spellwarding',47788:'Guardian Spirit',33206:'Pain Suppression',102342:'Ironbark',116849:'Life Cocoon',98008:'Spirit Link Totem',642:'Divine Shield'}
TK={61336:'Survival Instincts',22812:'Barkskin',102558:'Incarnation',50334:'Berserk',48792:'Icebound Fortitude',55233:'Vampiric Blood',115203:'Fortifying Brew',1241059:'Celestial Infusion',49028:'Dancing Rune Weapon',86659:'Guardian of Ancient Kings',31850:'Ardent Defender',187827:'Metamorphosis',22842:'Frenzied Regeneration'}
CD={633:600,6940:120,1022:300,98008:180,642:300}
R_=C.defaultdict(list); mins=C.Counter(); has=C.Counter(); D=[]
for run in sys.argv[1:]:
    try:
        R=M.resolve_ref(run,cache); pl=R.players(); casts=R.events('Casts','Friendlies',check=False); taken=R.events('DamageTaken','Friendlies',check=False); heals=R.events('Healing','Friendlies',check=False); act,ab=R.master()
    except (Exception,SystemExit) as x: print(run,'left out:',repr(x)[:90]); continue
    hp=C.defaultdict(list); hits=C.defaultdict(list); nm=lambda a:(lambda v:v.get('name') if isinstance(v,dict) else v)(ab.get(a)) or a
    for e in taken:
        g=e.get('targetID')
        if g in pl and e['type']=='damage':
            t=R.fs(e['timestamp']); m=e.get('maxHitPoints') or 0; am=e.get('amount',0)
            if m: hp[g].append((t,100*e['hitPoints']/m)); 
            hits[g].append((t,nm(e['abilityGameID']),am,e.get('absorbed') or 0,m,e.get('overkill') or 0,e.get('hitPoints')))
    for e in heals:
        g=e.get('targetID')
        if g in pl and e['type']=='heal' and e.get('maxHitPoints'): t=R.fs(e['timestamp']); hp[g].append((t-.001,100*max(0,e['hitPoints']-e.get('amount',0))/e['maxHitPoints'])); hp[g].append((t,100*e['hitPoints']/e['maxHitPoints']))
    for v in hp.values(): v.sort()
    def H(g,t):
        i=bisect.bisect_right(hp[g],(t,1e9))-1; return hp[g][i][1] if i>=0 else 100.
    dur=(R.end_ms-R.start_ms)/60000; press=C.defaultdict(list)
    for g in pl: has[pl[g]['spec']]+=dur
    mins['all']+=dur
    for e in casts:
        a=e.get('abilityGameID'); g=e.get('sourceID')
        if e['type']!='cast' or g not in pl: continue
        t=R.fs(e['timestamp']); press[g,a].append(t)
        if a not in EX and a not in TK: continue
        tg=e.get('targetID'); tg=tg if tg in pl else g
        ov=[u for u,v in hp[tg] if u<=t-.05 and v>=70]; since=t-ov[-1] if ov else 99
        mx=next((x[4] for x in hits[tg] if x[4]),1)
        b=sorted((h for h in hits[tg] if t-3<=h[0]<=t),key=lambda h:-h[2]); f=sorted((h for h in hits[tg] if t<h[0]<=t+3),key=lambda h:-h[2]-h[3])
        R_[a].append(dict(run=run,t=t,by=pl[g]['spec'],on=pl[tg]['spec'],self=tg==g,tank=pl[tg]['role']=='tank',hp=H(tg,t-.05),b1=H(tg,t-1),b2=H(tg,t-2),b4=H(tg,t-4),since=since,before=sum(h[2] for h in b)*100/mx,bname=b[0][1] if b else '',after=sum(h[2]+h[3] for h in f)*100/mx,aname=f[0][1] if f else ''))
    for g in hits:
        for h in hits[g]:
            if h[5] and h[6]==0:
                D.append(dict(run=run,t=h[0],spec=pl[g]['spec'],spell=h[1],hp2=H(g,h[0]-2),hp1=H(g,h[0]-.5),ready=[EX[a]+(' (own)' if x==g else '') for a in CD for x in pl if ({633:'Paladin',6940:'Paladin-Holy',1022:'Paladin',98008:'Shaman-Restoration',642:'Paladin'}[a] in pl[x]['spec']) and not any(0<=h[0]-u<CD[a] for u in press[x,a]) and not(a==642 and x!=g) and not(a==6940 and x==g)]))
q=lambda v,p:sorted(v)[int(p*(len(v)-1))] if v else 0
print('keys',len(sys.argv)-1,'minutes %.0f'%mins['all'])
print('| spell | caster | presses | a minute | tank/self | health at press p10/p25/median/p75/p90 | 1 s, 2 s, 4 s before (median) | s since over 70 (median) | taken 3 s before, 3 s after (median) |')
for a,v in sorted(R_.items(),key=lambda x:-len(x[1])):
    for by in sorted({x['by'] for x in v}):
        w=[x for x in v if x['by']==by]; h=[x['hp'] for x in w]
        print(f"| {EX.get(a) or TK[a]} {a} | {by} | {len(w)} | {len(w)/has[by]:.3f} | {sum(x['tank'] for x in w)}/{sum(x['self'] for x in w)} | {'/'.join('%.0f'%q(h,p) for p in(.1,.25,.5,.75,.9))} | {S.median(x['b1'] for x in w):.0f}, {S.median(x['b2'] for x in w):.0f}, {S.median(x['b4'] for x in w):.0f} | {S.median(x['since'] for x in w):.1f} | {S.median(x['before'] for x in w):.0f}, {S.median(x['after'] for x in w):.0f} |")
for a in(633,471195,6940,1022,98008,47788):
    for x in R_.get(a,[]): print(f"  {EX[a]} {x['run']} {x['t']:.0f} on {x['on']} {'self' if x['self'] else ''} hp {x['b4']:.0f}>{x['b2']:.0f}>{x['b1']:.0f}>{x['hp']:.0f}, before {x['before']:.0f}% {x['bname']}, after {x['after']:.0f}% {x['aname']}")
print('deaths',len(D),'with one ready',sum(bool([y for y in x['ready']]) for x in D),'Lay on Hands ready',sum(any('Lay' in y for y in x['ready']) for x in D))
for x in D: print('  ',x['run'],'%.0f'%x['t'],x['spec'],x['spell'],'hp 2 s before %.0f, .5 s %.0f'%(x['hp2'],x['hp1']),x['ready'])
