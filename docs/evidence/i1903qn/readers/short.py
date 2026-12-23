import sys; sys.path.insert(0,'r'); import mj
AURA={498:'DP',642:'Bub',108271:'Astral',118038:'DbtS',1966:'Feint',145629:'AMZ',31821:'AM',317929:'AM',97463:'Rally',432607:'Bulw',432496:'Bulw',6940:'Sac',465:'Devo',7702:'x',386208:'DS',48707:'AMS',55233:'VB',48792:'IBF'}
for s in ("qf","no","po"):
  for P in mj.load("h/"+s):
    if P['lv']!=24: continue
    m=P['mem']; hd=None
    for e in P['enc']:
        dead={}
        for x in P['ev']:
            if not e[1]<=x[0]<=e[2]+1: continue
            if (x[2],x[3])==('death','revived'): dead.pop(x[1],None)
            if (x[2],x[3])==('damage','taken') and x[4].get('killed') and x[1] in m:
                g=x[1]; d=x[4]; M=d['max_hp']; t=x[0]
                rows=[y for y in P['ev'] if y[1]==g and (y[2],y[3])==('damage','taken') and t-7<=y[0]<=t and (y[4].get('health_removed') or y[4].get('absorbed') or y[4].get('killed'))]
                f=lambda y:"%d:%.0f%s"%(y[4]['spell'] or 0,100*((y[4].get('health_removed')or 0)+(y[4].get('absorbed')or 0)+(y[4].get('overkill')or 0))/M,"p" if y[4].get('kind')=='periodic' else "")
                au=[AURA[int(a.split(':')[0])] for a in str(d.get('taken_auras') or '').split(',') if a and int(a.split(':')[0]) in AURA]
                hl=[k for k in dead if m[k]=='Holy']
                print(f"{s} {P['s']} +{t-e[1]:.0f} {m[g][:5]} by {d.get('source_entry')}/{d['spell']} short {100*(d.get('overkill') or 0)/M:.0f}% | before {100*(d.get('health_removed') or 0)/M:.0f}% |"," ".join(f(y) for y in rows[-9:]),"|",au,"| dead:",[m[k][:4] for k in dead])
                dead[g]=t
