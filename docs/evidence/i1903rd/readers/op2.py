"""First gather, 0-60 s: damage per non-tank by spell in % of its health, strikes' windows, tank distance, lowest health."""
import pickle,collections as C,math
rows=[]
for d in('qr','qz'):
  for k in 'aa ab ac ad ba bb bc bd'.split():
    P=pickle.load(open(f"{d}/{k}.pkl","rb")); m=P['mem']
    dm=C.defaultdict(float); cnt=C.Counter(); low={}; pos={}; st={}; vict=C.defaultdict(list); died=[]; kills=[]; heal=C.Counter(); mit=C.defaultdict(list)
    for t,g,f,y,p,x,z in P['ev']:
        if t>62: break
        n=m.get(g,'-')[:4]
        if x and n!='-': pos[n]=(x,z)
        if f=='damage' and y=='taken' and n not in('-','Bloo') and (p.get('source_entry')or 0)>200000 and p.get('max_hp'):
            s=p['spell'];pc=100*p['damage']/p['max_hp']; dm[n,s]+=pc; cnt[n,s]+=1
            low[n]=min(low.get(n,(999,0)),(100*p['hp']/p['max_hp'],round(t,1)))
            if s==1238439:
                bl=pos.get('Bloo'); vict[p['source_guid'][-3:]].append((round(t,1),n,round(pc),round(math.dist(bl,pos[n])) if bl and n in pos else -1)); mit[n].append(p.get('damage_mult'))
        if f=='pull' and y=='chain' and p.get('result')in('stand','gathered'): st[p['result']]=round(t,1)
        if f=='death' and y=='died': died.append((round(t,1),n))
    print(d,k,st,'died',died,'low',{n:(round(a),b) for n,(a,b) in low.items()})
    print('   striker%',{n:(cnt[n,1238439],round(dm[n,1238439])) for n in('Arms','Elem','Holy','Subt') if cnt[n,1238439]},'pool%',{n:(cnt[n,1297699]+cnt[n,1297701],round(dm[n,1297699]+dm[n,1297701])) for n in('Arms','Elem','Holy','Subt')})
    for s,v in vict.items(): 
        runs=[]
        for a in v:
            if runs and runs[-1][1]==a[1] and a[0]-runs[-1][-1]<2.5: runs[-1][2]+=1; runs[-1][3]+=a[2]; runs[-1][-1]=a[0]
            else: runs.append([a[0],a[1],1,a[2],a[3],a[0]])
        print('     striker',s,[(r[0],r[-1],r[1],f"x{r[2]}",f"{r[3]}%",f"{r[4]}yd") for r in runs])
