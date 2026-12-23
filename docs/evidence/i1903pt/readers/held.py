from plib import *
# all events of one member in a window
k,sp,t0,t1=sys.argv[1],sys.argv[2],int(sys.argv[3]),int(sys.argv[4]);g=PR[k]['m'][sp]['g']
last=None
for t,f,ty,p in db.execute("select t,feature,type,payload from event where run_id=3 and guid=? and t between ? and ? order by t",(g,t0,t1)):
    if f in('combat','rotation') and ty in('damage.done','damage','heal','aura'): continue
    print(f"{(t-t0)/1000:6.1f} {f}.{ty} {p[:230]}")
