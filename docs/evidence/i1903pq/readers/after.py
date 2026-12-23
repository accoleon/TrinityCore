"""Runs of strikes on a member with the tank alive and near (causes 4-7): what the tank pressed between the creature joining the fight and the strike, and whether the new rows would have struck it."""
import json,pickle,collections as C
E=json.load(open('eps2.json')); by=C.defaultdict(list)
for o in E:
    if o['cause'][0] in '4567': by[o['key']].append(o)
OFF={47528,56222,49576,48707,49039,48743,48792,55233,20594,46585,48265,108199,1297761}; HELD={50842,43265,195292}
R=C.defaultdict(lambda:[0,0.,0.]); rows=[]; press=C.Counter()
for k,os in by.items():
    P=pickle.load(open('pk/%s.pkl'%k,'rb')); m=P['mem']; ev=P['ev']; dd=C.Counter(e[1] for e in ev if (e[2],e[3])==('damage','done'))
    T=max([g for g in m if m[g] in('Blood','Brewmaster')],key=lambda g:dd[g])
    join={}; ft={}; conceal=[e[0] for e in ev if (e[2],e[3])==('passage','result') and e[4].get('means')=='conceal']
    for e in ev:
        c=None
        if (e[2],e[3])==('pull','engaged'): c=e[4]['guid'][-4:]
        elif (e[2],e[3])==('damage','done'): c=e[4]['target_guid'][-4:]; 
        elif (e[2],e[3])==('damage','taken') and e[4]['source_guid'].startswith('Creature'): c=e[4]['source_guid'][-4:]
        if c: join.setdefault(c,e[0])
        if c and e[1]==T and (e[2],e[3])==('damage','done'): ft.setdefault(c,e[0])
    ca=[(e[0]-e[4].get('read_ms',300)/1000,e[4]['spell'],e[4].get('runes_before')) for e in ev if e[1]==T and e[2]=='rotation' and e[3] in('cast_verified','cast_unverified')]
    for o in os:
        s=o['t1']-o['t0']+2; c=o['cause'][0]
        if m[T]!='Blood': g='Brewmaster key'
        else:
            j=max(join.get(o['cg'],o['t0']),o['t0']-12); f=min(ft.get(o['cg'],1e9),o['t0'])
            q=[x for x in ca if j<=x[0]<f and x[1] not in OFF]; other=[x for x in q if x[1] not in HELD]; press.update(x[1] for x in q) if c in'456' else 0
            runes=[x[2] for x in ca if j-3<=x[0]<=o['t0'] and x[2] is not None]
            t=o['t0']-j
            if c in '45': g='unstruck: '+('a free global or more spent elsewhere' if other or (t>=2.5 and not q) else 'under one global to answer' if t<1.5 else 'already on the three strikes')
            elif c=='6': g='struck late: '+('a free global or more spent elsewhere' if other else 'no global between')
            else:
                g='over the tank: '+('first 6 s' if t<6 else 'later')
            rows.append((c,k,o['t0'],o['c'],o['who'],round(t,1),[(round(x[0]-j,1),x[1],x[2]) for x in q],'runes',runes[-2:],g))
        cc=any(-1<=o['t0']-x<=25 for x in conceal); r=R[c,g,cc]; r[0]+=1; r[1]+=s/24; r[2]+=o['dmg']/24
for k,v in sorted(R.items()): print(k,v[0],round(v[1],2),'s a key',round(v[2],2),'damage')
print('pressed before the first strike',press.most_common(12))
for r in rows:
    if r[0] in '456': print(r)
