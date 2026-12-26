"""What ends each Cryo Surge in the logs when two and more members bear one: the dispel with its caster and spell, any own cast in the 0.4 s before the end, or the aura's length. All players' dispel, debuff and cast events."""
import base,json,pathlib,collections as C,sys
m=base.MC();L=json.load(open(base.W+'logs.json'));CC=m.WclCache(pathlib.Path('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs'))
tot=C.Counter();E=C.Counter();by=C.Counter();own=C.Counter();dur=C.defaultdict(list)
for r in L:
    S=base.log(r);R=m.resolve_ref(r,CC);A,ab=R.master();lo,hi=S['from'],S['to'];M=S['members']
    try: D=list(R.events('Debuffs','Friendlies',lo-15,hi+5,check=False));X=list(R.events('Dispels','Friendlies',lo-15,hi+5,check=False))
    except BaseException as x: print(r,'ERR',str(x)[:200]);continue
    ow=R.owner();on={};iv=[]
    for e in D:
        if e['abilityGameID']!=1239860: continue
        t=R.fs(e['timestamp']);g=e.get('targetID')
        if e['type'] in('applydebuff',): on[g]=t
        elif e['type']=='removedebuff' and g in on: iv.append((on.pop(g),t,g))
    dp=[(R.fs(e['timestamp']),ow.get(e.get('sourceID'),e.get('sourceID')),e['abilityGameID'],e.get('targetID')) for e in X if e.get('extraAbilityGameID')==1239860]
    for a,b,g in iv:
        two=any(q!=g and x<b and y>a for x,y,q in iv);k='two' if two else 'one';tot[k]+=1
        d=[x for x in dp if x[3]==g and abs(x[0]-b)<.3]
        nm=lambda s:(ab.get(s,{}).get('name') if isinstance(ab.get(s),dict) else ab.get(s)) or s
        if d: how='dispel';by[(k,M.get(d[0][1],('?','pet'))[1],nm(d[0][2]),'self' if d[0][1]==g else 'other')]+=1
        else:
            c=[x for x in S['casts'] if x[1]==g and -.45<x[0]-b<.1];how='own cast' if c else 'nothing seen'
            for x in c[-2:]: own[(k,M[g][1],nm(x[2]))]+=1
        E[(k,how)]+=1;dur[(k,how)].append(round(b-a,1))
print(tot);[print(k,v,'length median',sorted(dur[k])[len(dur[k])//2],'max',max(dur[k])) for k,v in E.items()]
print('dispels');[print('  ',k,v) for k,v in by.most_common(24)];print('own casts');[print('  ',k,v) for k,v in own.most_common(16)]
