"""lg.py RUN T0 T1 [part,...]: one logged stretch second by second: damage per target, health left, casts, damage taken, heals. usage: uv run --with click python3 lg.py 24460440 0 120"""
import sys,json,collections as C,importlib.machinery,importlib.util
W='/home/accoleon/wowmidnight/'; sys.path[:0]=[W+'tools/lib',W+'tools/mplus-compare']
l=importlib.machinery.SourceFileLoader('mc',W+'tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); M=importlib.util.module_from_spec(s); sys.modules['mc']=M; l.exec_module(M)
cache=M.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')
run,T0,T1=sys.argv[1],float(sys.argv[2]),float(sys.argv[3]); what=(sys.argv[4] if len(sys.argv)>4 else 'targets,damage,casts,taken').split(',')
R=M.resolve_ref(run,cache); pl=R.players(); act,ab=R.master(); own=R.owner()
nm=lambda a:(lambda v:v.get('name') if isinstance(v,dict) else v)(ab.get(a)) or a
an=lambda a:(lambda v:v.get('name') if isinstance(v,dict) else v)(act.get(a)) or a
sp={g:pl[g]['spec'].split('-')[1][:5] for g in pl}
E=lambda k,h='Friendlies':[(R.fs(e['timestamp']),e) for e in R.events(k,h,check=False) if T0<=R.fs(e['timestamp'])<=T1]
dd=E('DamageDone'); key=lambda e:(e.get('targetID'),e.get('targetInstance') or 1)
who=lambda e:sp.get(e.get('sourceID')) or sp.get(own(e.get('sourceID')) if callable(own) else own.get(e.get('sourceID')),'?')
first={};last={};hp={};mx={};dmg=C.Counter();H=C.defaultdict(dict)
for t,e in dd:
    if e['type']!='damage' or e.get('targetID') in pl: continue
    k=key(e); first.setdefault(k,t); last[k]=t; a=e.get('amount',0)+(e.get('absorbed') or 0); dmg[k]+=a
    if e.get('maxHitPoints'): mx[k]=e['maxHitPoints']; hp[k]=e['hitPoints']; H[k][int(t)]=100*e['hitPoints']/e['maxHitPoints']
if 'targets' in what:
    print('target | max health M | first hit | last hit | health at the last hit % | health by 5 s')
    for k in sorted(first,key=first.get):
        if k not in mx: print(an(k[0]),k,'no health',round(first[k],1),dmg[k]/1e6); continue
        h=H[k]; line=[]; v=100
        for t in range(int(T0),int(T1)+1):
            v=h.get(t,v)
            if t%5==0: line.append('-' if t<first[k] else '.' if t>last[k]+1 else '%.0f'%v)
        print(f"{an(k[0])[:22]:22} {k[1]} {mx[k]/1e6:6.1f} {first[k]:6.1f} {last[k]:6.1f} {100*hp[k]/mx[k]:4.0f} | {' '.join(line)}")
if 'damage' in what:
    B=C.defaultdict(C.Counter); N=C.defaultdict(set)
    for t,e in dd:
        if e['type']=='damage' and e.get('targetID') not in pl: a=e.get('amount',0)+(e.get('absorbed') or 0); b=int(t//5*5); B[b][who(e)]+=a; B[b]['all']+=a; N[b].add(key(e))
    print('5 s | M/s all | per player | creatures struck | creatures alive')
    for b in sorted(B): print(b,'%.2f'%(B[b]['all']/5e6),{k:round(v/5e6,2) for k,v in B[b].most_common() if k!='all'},len(N[b]),sum(first[k]<=b+5 and last[k]>=b+5 for k in first))
if 'casts' in what:
    for g in pl:
        print('##',pl[g]['spec']); out=[]
        for t,e in E('Casts'):
            if e.get('sourceID')==g and e['type'] in('cast','begincast') and nm(e['abilityGameID']) not in('Melee','Shoot'): out.append(('*' if e['type']=='begincast' else '')+f"{t:.1f} {nm(e['abilityGameID'])}"+(f">{sp[e['targetID']]}" if e.get('targetID') in pl and e['targetID']!=g else ''))
        print('; '.join(out))
if 'taken' in what:
    B=C.defaultdict(C.Counter); S=C.defaultdict(C.Counter); low={}
    for t,e in E('DamageTaken'):
        g=e.get('targetID')
        if g not in pl or e['type']!='damage': continue
        a=e.get('amount',0)+(e.get('absorbed') or 0); b=int(t//5*5); B[b][sp[g]]+=a; S[sp[g]][nm(e['abilityGameID'])]+=a
        if e.get('maxHitPoints'): low[b,sp[g]]=min(low.get((b,sp[g]),100),100*e['hitPoints']/e['maxHitPoints'])
    print('taken per 5 s, k (lowest health %)')
    for b in sorted(B): print(b,{k:f"{v/1e3:.0f}({low.get((b,k),100):.0f})" for k,v in B[b].most_common()})
    for k in S: print(k,{a:round(v/1e3) for a,v in S[k].most_common(8)})
if 'swings' in what:
    B=C.defaultdict(C.Counter)
    for t,e in E('DamageTaken'):
        if nm(e['abilityGameID'])=='Melee' and e.get('targetID') in pl: B[int(t//5*5)][sp[e['targetID']]]+=1
    print('swings per 5 s',{b:dict(v) for b,v in sorted(B.items())})
if 'enemy' in what:
    for t,e in E('Casts','Enemies'):
        if e['type'] in('cast','begincast') and nm(e['abilityGameID'])!='Melee': print(f"{t:.1f} {e['type']} {an(e['sourceID'])}#{e.get('sourceInstance') or 1} {nm(e['abilityGameID'])} {e['abilityGameID']} > {sp.get(e.get('targetID'),'')}")
