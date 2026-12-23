# every 6940 the healer casts at Nalorakk: whether it was marked (1242869 on it / hit by 1242887 while it stood), what it took from it
import sys; sys.path.insert(0,'/tmp/rc/ev/i1903qz/readers'); import mj
for d,lab in (('/tmp/rc/pz','qz'),('/tmp/rc/pr','qr')):
    for P in mj.load(d):
        hl=[g for g,q in P['mem'].items() if q=='Holy'][0]
        for n,x in enumerate([x for x in P["enc"] if x[0]=="Nalorakk"],1):
            E=[(e[0]-x[1],e) for e in P['ev'] if x[1]-1<e[0]<=x[2]+1]
            for t,e in E:
                if e[1]==hl and e[2:4]==('rotation','external_cast') and e[4]['spell']==6940:
                    s=[(round(u-t,1),f[4]['original']//1000,f[4]['health_removed']//1000) for u,f in E if f[1]==hl and f[2:4]==('damage','taken') and f[4]['spell']==6940 and 0<=u-t<13]
                    h=[(round(u,1),'KILLED' if f[4]['killed'] else 'lived') for u,f in E if f[1]==hl and f[2:4]==('damage','taken') and f[4]['spell']==1242887 and 0<=u-t<5]
                    print(lab,P['s'],n,round(t,1),e[4].get('row'),e[4]['target'][:8],'share taken',s,'own Maul',h)
