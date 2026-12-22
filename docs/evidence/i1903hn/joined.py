import pickle,sys,math
for f in sys.argv[1:]:
    P=pickle.load(open(f,'rb'))
    for s,p in sorted(P.items()):
        M=p['members'];tank=[g for g,v in M.items() if v=='Brew'][0];R=p['rows']
        rg=next((t for t,g,k,x,y,d in R if k=='pull.chain' and d['result']=='regroup' and 0<t<60),None)
        st=next((t for t,g,k,x,y,d in R if k=='pull.chain' and d['result']=='stand' and 0<t<70),None)
        if not rg: continue
        end=(st or rg+15)+30
        print('==',s,'regroup',round(rg,1),'stand',st and round(st,1))
        for t,g,k,x,y,d in R:
            if k=='pull.engaged' and 0<t<end and not d['in_pack']:
                pos={}
                for t2,g2,k2,x2,y2,d2 in R:
                    if x2 and t-2.5<t2<=t+.3: pos[M[g2]]=round(math.dist((x2,y2),(d['x'],d['y'])))
                fh=next(((round(t2,1),M[g2],d2.get('spell')) for t2,g2,k2,x2,y2,d2 in R if k2=='damage.done' and d2['target_guid']==d['guid'] and t2<=t+1),None)
                print('  ',round(t-rg,1),d['entry'],d['name'],d['spawn_id'],'at',round(d['x']),round(d['y']),'victim',d['victim'][:-2],'yd',pos,'first hit',fh)
