import sqlite3,sys
res={}
labels=[]
for arg in sys.argv[1:]:
    lab,path=arg.split('=',1); labels.append(lab)
    db=sqlite3.connect('file:%s?mode=ro'%path,uri=True)
    for inst,run,route,st in db.execute("select instance_id,run_id,route,started_ms from keystone_run"):
        b=[0]*21
        for k,a in db.execute("select cast((t-?)/10000 as int),sum(amount+coalesce(absorbed,0)) from damage_done where run_id=? and instance_id=? and t>=? and t<? group by 1",(st+120000,run,inst,st+120000,st+330000)):
            if 0<=k<21:b[k]=a
        res[(route,lab)]=b
print('damage per second (thousand) in each 10 s from second 120 (column = window start)')
print('%-22s'%'party',' '.join('%5d'%(120+10*i) for i in range(21)),'  mean')
for route in sorted({r for r,_ in res}):
    for lab in labels:
        if (route,lab) in res:
            b=res[(route,lab)]; print('%-22s'%(route+' '+lab),' '.join('%5d'%(x/10000) for x in b),'%6d'%(sum(b)/210000))
