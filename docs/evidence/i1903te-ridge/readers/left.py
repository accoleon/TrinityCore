"""The puller's decisions to leave what is left of the first gather for the next pack: each change of the refusal, with the fight's forecast."""
import base,sec,mark,sys
for d in sys.argv[1:]:
    for S in base.keys(d):
        if any(t<=S['to'] for t,g in S['dead']): continue
        m=mark.marks(S);o=S['from'];last=None;out=[]
        for e in S['ev']:
            if e[2]=='pull' and e[3]=='leftover' and m['under6']-5<=e[0]-o<=m['next']+1:
                p=e[4];g=lambda k:round(p[k],1) if isinstance(p.get(k),(int,float)) else p.get(k)
                out.append(f"{e[0]-o:.0f}s {p.get('result')} {p.get('why')} creatures {g('creatures')} fought_h {g('fought_health')} fought_s {g('fought_s')} arrive {g('arrive_s')} saved {g('saved_s')} surv {g('proj_survival_s')} spare {g('spare_share_s')} chance {g('chance')}")
        print(d,S['label'],{k:round(v or 0) for k,v in m.items() if k in('under6','under3','avatar','next')});[print('    ',x) for x in out[:9]]
