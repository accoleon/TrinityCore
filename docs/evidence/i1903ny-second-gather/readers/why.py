from base import *
c=open_db(sys.argv[1]); run=int(sys.argv[2]); want,sp0,a,b=sys.argv[3],int(sys.argv[4]),int(sys.argv[5]),int(sys.argv[6])
for n,i,s,rt,M in keys(c,run):
    if n!=want: continue
    t=gathered(c,run,M)[1]; g=[g for g in M if M[g][1]==sp0][0]; last=None
    for x,f,ty,p in c.execute("select t,feature,type,payload from event_row where run_id=? and guid=? and t between ? and ? and type not in ('aura','order','entry','cast_verified','leg','interrupt') order by t",(run,g,t+a*1000,t+b*1000)):
        j=json.loads(p); k=(f,ty,str(j.get('reason') or j.get('result') or j.get('why') or j.get('what') or ''))
        if k==last: continue
        last=k; print('%+.1f'%((x-t)/1000),f,ty,k[2][:70],str(j.get('kind') or j.get('target') or j.get('name') or '')[:30], j.get('seconds',''),j.get('distance',''))
