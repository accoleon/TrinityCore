exec(open('refs.py').read().split("for f in sorted")[0])
SP={478:(0,0)}
import subprocess,csv
q=subprocess.run(['/home/accoleon/wowmidnight/tools/observe/observe','i1903nm','db','--database','world',"SELECT guid,position_x,position_y FROM creature WHERE map=2825 AND id IN (244941,245638,245698,245716,245750)"],capture_output=True,text=True,cwd=W).stdout.split('\n')[1:]
SP={int(l.split()[0])%100000:(float(l.split()[1]),float(l.split()[2])) for l in q if len(l.split())==3 and l.split()[0].isdigit()}
for run in [24953478,23351536,24460440,23320902,27677950,26968381]:
    d=json.load(open(W+f'docs/reference/mplus/den-of-nalorakk/{run}.json')); r=mc.resolve_ref(str(run),cache); act,ab=r.master(); pl=r.players()
    b=[p for p in d['pulls'] if p['wow_encounter_id']==3207][0]['fight_start_s']
    pos=C.defaultdict(list)
    for kind in('Casts','DamageTaken','Healing'):
        for e in r.events(kind,'Friendlies',check=False):
            w=e.get('sourceID') if e.get('resourceActor')==1 else e.get('targetID')
            if w in pl and e.get('x') is not None: pos[w].append((r.fs(e['timestamp']),e['y']/100,-e['x']/100))
    print('==',run,'boss',round(b),end=': ')
    for e in r.events('Casts','Friendlies',check=False):
        t=r.fs(e['timestamp'])
        if e.get('abilityGameID') in(1239001,1239300,1239040,1239041) and t<b:
            p=min(pos[e['sourceID']],key=lambda z:abs(z[0]-t-1)); n=sorted((round(((p[1]-x)**2+(p[2]-y)**2)**.5),k) for k,(x,y) in SP.items())[:2]
            print(f"{t:.0f} {e['type'][:5]} {ab.get(e['abilityGameID']) if 0 else e['abilityGameID']} {pl[e['sourceID']]['spec'][:14]} near {n} (dt {p[0]-t:.0f})",end='; ')
    print()
