import sqlite3,sys,json,statistics as S
v=[]
for d in sys.argv[1:]:
    c=sqlite3.connect('file:%s?mode=ro'%d,uri=True); a={}
    for t,i,p in c.execute("select t,instance_id,payload from event_row where feature='controller' and type='order' and payload like '%\"kind\":\"soak\"%' order by t"):
        p=json.loads(p); k=(i,p['order_id'])
        if p['state']=='accepted': a[k]=(t,p['distance'])
        elif p['state']=='landed' and k in a and a[k][1]>15: v.append((a[k][1]-2)/((t-a[k][0])/1000))
print(len(v),'orders over 15 yd: yd/s deciles',[round(x,1) for x in S.quantiles(v,n=10)])
