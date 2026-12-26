# Every event of a logged Mythic+ run in a window, as text lines: casts of both sides, damage taken, deaths.
# uv run --with click logdump.py RUN FROM TO
import importlib.util,importlib.machinery,sys,collections as C
W='/home/accoleon/wowmidnight/'; sys.path[:0]=[W+'tools/lib',W+'tools/mplus-compare']
l=importlib.machinery.SourceFileLoader('mc',W+'tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); mc=importlib.util.module_from_spec(s); sys.modules['mc']=mc; l.exec_module(mc)
r=mc.resolve_ref(sys.argv[1],mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')); a,b=float(sys.argv[2]),float(sys.argv[3])
pl=r.players(); act,ab=r.master(); own=r.owner()
nm=lambda q:(lambda v:v.get('name') if isinstance(v,dict) else v)(ab.get(q)) or str(q)
sh=lambda i:pl[i]['spec'].split('-')[-1][:6] if i in pl else (('pet:'+act.get(i,{}).get('name','?')) if own.get(i,i) in pl else act.get(i,{}).get('name','?'))
def who(i,n): return sh(i)+(f'#{n}' if n else '')
L=[]
for kind,side in (('Casts','Friendlies'),('Casts','Enemies'),('DamageTaken','Friendlies'),('Healing','Friendlies'),('Buffs','Friendlies'),('Debuffs','Friendlies'),('Debuffs','Enemies'),('Interrupts','Friendlies'),('Deaths','Friendlies'),('Deaths','Enemies'),('Buffs','Enemies')):
    try: ev=list(r.events(kind,side,check=False))
    except Exception as x: print('no',kind,side,repr(x)[:100],file=sys.stderr); continue
    for e in ev:
        t=r.fs(e['timestamp'])
        if not a<=t<=b: continue
        g=e.get('abilityGameID') or 0; x=''
        for k in ('amount','absorbed','overheal','mitigated','unmitigatedAmount','stack','hitPoints','maxHitPoints','x','y','extraAbilityGameID','tick','fake'):
            if e.get(k) is not None: x+=f' {k}={e[k]}'
        L.append((t,kind[:5]+side[0],e['type'],who(e.get('sourceID'),e.get('sourceInstance')),nm(g),g,who(e.get('targetID'),e.get('targetInstance')),x))
for q in sorted(L,key=lambda q:q[0]): print('%.2f|%s|%s|%s|%s|%s|%s|%s'%q)
