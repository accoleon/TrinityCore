from gproj import *
import sys
STR=[241816]*3
def show(s,t,name,tg,draw,**k):
    d=row(s,t); r=project(L,s,d,tg,draw,**k); return f"{name} n{len(tg)} chance {r['x']:.2f} tank {1-math.exp(-r['tank']):.2f} oth {1-math.exp(-r['oth']):.2f} kill {r['kill']:.0f}"
for o in J:
    if not o['carry'] or 'Sentinel' in str(o['boss']) or o['t']>900: continue
    s,t,lv=o['key'],o['t'],o['lv']
    f=lambda p:[ENT[x] for n in p for x in ROUTE['blood'][n]]
    mk=lambda ps,ex=():[T(lv,e,0,0,None,i+1) for i,p in enumerate(ps) for e in f([p])]+[T(lv,e,8,0,None,90) for e in ex]
    ex=[x[1] for x in o['extra'] if x[3]!='summon']
    d=row(s,t)
    print(s,lv,round(t),'model from',min(F['DEC'][s],key=lambda x:abs(x[0]-t))[0],'burst',round(d['burst_ready'],2),'heal',round(d['party_heal']),'joined',ex,'died',len(o['died']))
    for b in (0.,1.):
        print('   burst',b,'|',show(s,t,'8+9',mk([8,9]),18,burst=b),'|',show(s,t,'8',mk([8]),4,burst=b),'|',show(s,t,'9',mk([9]),4,burst=b),'|',show(s,t,'+joined',mk([8,9],ex),18,burst=b),'|',show(s,t,'+Spirit',mk([8,9],[245855]),18,burst=b),'|',show(s,t,'8+Spirit',mk([8],[245855]),10,burst=b))
