# per Sentinel pull with hits: shroud waves; spawns; what the interrupts of the last 15 s before each hit went to
import pickle,collections as C
D={'qr':'/home/accoleon/wowmidnight-runtime/evidence/i1903qr/work/p','qf':'/tmp/qw/qf/p'}
CD={'Bloo':15,'Elem':12,'Arms':15,'Subt':15}
for s in('qr','qf'):
  for k in ('ba','bb','bc','bd','aa','ab','ac','ad'):
    P=pickle.load(open(f'{D[s]}/{k}.pkl','rb'))
    for nm,a,b,res,h,i in P['enc']:
        if nm!='Sentinel of Winter': continue
        b=b or 1e9; w=[];rows=[]
        dead={}
        for e in P['ev']:
            if not a<=e[0]<=b: continue
            p=e[4]
            if e[2]=='damage' and e[3]=='taken' and p.get('spell')==1235829:
                if not w or e[0]-w[-1][0]>.5 or w[-1][1]!=p['source_guid']: w.append([e[0],p['source_guid'],0,0])
                w[-1][2]+=p.get('health_removed',0)/max(1,p.get('max_hp',1)); w[-1][3]+=1
            if e[2]=='death': dead.setdefault(P['mem'][e[1]][:4],[]).append((round(e[0]-a,1),e[3]))
            if e[2]=='rotation' and e[3]=='interrupt' and p.get('what')=='kick': rows.append((e[0],P['mem'][e[1]][:4],p['spell'],p['victim_entry']))
        if not w: continue
        print(s,k,round(a),res,'deaths',{x:y for x,y in dead.items()})
        for t,g,h,n in w:
            print('  land %.1f +%.1f src %s hits %d %.2fh | kicks last 15s:'%(t,t-a,g[-3:],n,h),[(round(t-r[0],1),r[1],'Shroud' if r[2]==1235829 else (r[2],r[3])) for r in rows if t-16<r[0]<t])
