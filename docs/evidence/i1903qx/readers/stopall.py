"""stopall.py: every gather a creature outside the plan joined: when, how many of the gather were still to draw, and what the stop rule projects there."""
from gproj import *
R='/home/accoleon/wowmidnight-runtime/evidence/i1903qr/work/p/'; fires=0;asked=0
for o in J:
    ex=[x for x in o['extra'] if x[3]!='summon']
    if not ex or o['boss'] and 'Sentinel' in str(o['boss']): continue
    P=pickle.load(open(R+o['key']+'.pkl','rb'))
    eng=[(e[0],e[4]) for e in P['ev'] if e[2]=='pull' and e[3]=='engaged' and o['t']-1<=e[0]<=o['t1'] and e[4].get('entry')]
    own=[(t,d['entry']) for t,d in eng if d.get('in_pack')]; out=[(t,d['entry']) for t,d in eng if not d.get('in_pack')]
    line=[]
    for t0 in sorted({round(t,1) for t,_ in out}):
        f=[e for t,e in own if t<=t0+.05]; u=[e for t,e in own if t>t0+.05 and t<o['t']+90]; j=[e for t,e in out if t<=t0+.1 and e in L_E] if 0 else [e for t,e in out if t<=t0+.1]
        if not u: line.append('+%.0fs %d joined, nobody left to draw'%(t0-o['t'],len(j))); continue
        try:
            d=row(o['key'],o['t']); r=project(L,o['key'],d,[T(o['lv'],e,0,0,None,1) for e in f+j]+[T(o['lv'],e,8,0,None,2) for e in u],8,burst=0.); asked+=1; s=r['x']>.25; fires+=s
            line.append('+%.0fs %d joined, %d fight, %d to draw: chance %.2f%s'%(t0-o['t'],len(j),len(f),len(u),r['x'],' STOPS' if s else ''))
        except Exception as x: line.append('+%.0fs no row for %s'%(t0-o['t'],x))
    print(o['key'],o['lv'],round(o['t']),'carry' if o['carry'] else '-','died',len(o['died']),'|',' ; '.join(line))
print('asked',asked,'stops',fires)
