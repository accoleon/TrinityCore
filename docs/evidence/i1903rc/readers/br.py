import sys; sys.path.insert(0,'/tmp/rc/ev/i1903qz/readers'); import mj
for d,lab in (('/tmp/rc/pz','qz'),('/tmp/rc/pr','qr')):
    for P in mj.load(d):
        for k,x in enumerate([x for x in P["enc"] if x[0]=="Nalorakk"],1):
            for e in P['ev']:
                if x[1]<=e[0]<=x[2]+1 and ('battle_res' in e[3] or e[4].get('kind')=='battle_res') and e[4].get('state') not in('accepted',): print(lab,P['s'],k,round(e[0]-x[1],1),e[3],{a:b for a,b in e[4].items() if a not in('party','kind','spell_name','target_guid','target_entry','attempt','replaces','order_id')})
            print([ (round(e[0]-x[1]),e[4]['spell']) for e in P['ev'] if x[1]<=e[0]<=x[2]+1 and e[2:4]==('damage','taken') and e[4]['spell']==1255577])
