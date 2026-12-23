import sys; sys.path.insert(0,'/tmp/rc/ev/i1903qz/readers'); import mj
M=[9,34,74,99,139.5,164,205,229,270,294]; O=[20.5,45.5,85.5,110.5,150.5,175.5,215.5,240.5,280.5]
for d,lab in (('/tmp/rc/pz','qz'),('/tmp/rc/pr','qr')):
    for P in mj.load(d):
        hl=[g for g,s in P['mem'].items() if s=='Holy'][0]
        for k,x in enumerate([x for x in P["enc"] if x[0]=="Nalorakk"],1):
            o=[]
            for e in P['ev']:
                t=e[0]-x[1]
                if x[1]-12<e[0]<=x[2] and e[1]==hl and e[2:4]==('metrics','aura') and e[4].get('spell')==1307578:
                    o.append((round(t,1),e[4]['what'],round((e[4].get('amount0') or 0)/1000)))
            ab=[(round(e[0]-x[1]),e[4]['spell'],a) for e in P['ev'] if x[1]<e[0]<=x[2] and e[1]==hl and e[2:4]==('damage','taken') for a in str(e[4].get('absorbs') or '').split(',') if a.startswith('1307578')]
            am=[round(e[0]-x[1],1) for e in P['ev'] if x[1]-5<e[0]<=x[2] and e[1]==hl and e[2:4]==('metrics','aura') and e[4].get('spell')==31821 and e[4]['what']=='apply']
            print(lab,P['s'],k,'len',round(x[2]-x[1]),'trinket',o,'absorbed',ab,'Aura Mastery',am)
