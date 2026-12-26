"""logsplit.py LIBDIR RUN..: the logged parties: the stretches on the ridge (x 4400 to 4560, y -5520 to -5260) in which the healer is over 45 yd from the tank for 3 s and more, and the longest distance"""
import sys,math,collections as C
sys.path.insert(0,sys.argv[1]); LR=sys.argv[2:]
for run in LR:
    sys.argv=['x',run]
    for m in ('lib',): sys.modules.pop(m,None)
    try:
        from lib import mc
        r=mc.resolve_ref(run,mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs'))
    except Exception as e: print(run,'no',repr(e)); continue
    pl=r.players(); pos=C.defaultdict(dict)
    for dt in ('DamageDone','DamageTaken','Casts','Healing'):
        try: ev=r.events(dt,'Friendlies',check=False,resources=True)
        except TypeError: ev=r.events(dt,'Friendlies',check=False)
        for e in ev:
            if 'x' not in e: continue
            a=e['sourceID'] if e.get('resourceActor')==1 else e['targetID']
            if a in pl: pos[a][round(r.fs(e['timestamp']))]=(e['y']/100,-e['x']/100)
    T=[a for a in pl if pl[a]['spec'].split('-')[1] in('Blood','Guardian','Protection','Brewmaster','Vengeance')][0]
    H=[a for a in pl if pl[a]['spec'].split('-')[1] in('Holy','Restoration','Discipline','Mistweaver','Preservation')][0]
    both=[]; far=[]
    for s in sorted(pos[H]):
        q=next((pos[T][s+d] for d in(0,1,-1) if s+d in pos[T]),None); h=pos[H][s]
        if not q or not(4400<h[0]<4560 and -5520<h[1]<-5260): continue
        d=math.dist(q,h); both.append((d,s)); 
        if d>45: far.append(s)
    S=[]
    for s in far:
        if S and s-S[-1][1]<=3: S[-1][1]=s
        else: S.append([s,s])
    print(run,pl[T]['spec'],pl[H]['spec'],'seconds',len(both),'over 45 yd',len(far),'stretches',[(a,b) for a,b in S if b-a>=3],'widest',[(round(d),s) for d,s in sorted(both)[-3:]])
