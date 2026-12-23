# After the healer's death: when each other member dies and to what, battle resurrection orders and holds, and the tank's Echo hits (1255577).
import sys, collections as C; sys.path.insert(0,'/tmp/rc/ev/i1903qz/readers'); import mj
for d,lab in (('/tmp/rc/pz','qz'),('/tmp/rc/pr','qr')):
    H=0;T=0.
    for P in mj.load(d):
        hl=[g for g,s in P['mem'].items() if s=='Holy'][0]
        for k,x in enumerate([x for x in P["enc"] if x[0]=="Nalorakk"],1):
            E=[(e[0]-x[1],e) for e in P['ev'] if x[1]<=e[0]<=x[2]+1]
            de=[(round(t),P['mem'].get(e[1],'?')[:4],e[4]['spell'],e[4].get('source','')[:12]) for t,e in E if e[2:4]==('damage','taken') and e[4]['killed'] and e[1] in P['mem']]
            br=C.Counter((e[3],e[4].get('reason') or e[4].get('why') or '',e[4].get('state','')) for t,e in E if 'res' in e[3] and 'battle' in (e[3]+str(e[4].get('kind',''))))
            res=[(round(t),e[3],{a:b for a,b in e[4].items() if a in('reason','why','target','state','charges','bot')}) for t,e in E if 'battle_res' in e[3] or e[4].get('kind')=='battle_res'][:4]
            ech=sum(e[2:4]==('damage','taken') and e[4]['spell']==1255577 for t,e in E); H+=ech; T+=x[2]-x[1]
            print(lab,P['s'],k,'len',round(x[2]-x[1]),'deaths',de,'| echo',ech); print('     ',dict(br),res)
    print(lab,'Echo hits a minute',round(H/T*60,2))
