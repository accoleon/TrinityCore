from plib import *
lo,hi=int(sys.argv[1]),int(sys.argv[2])
for s in AR:
    L_=C.Counter();n=C.Counter();CF=C.Counter();dealt=0;tot=0;nt=0;far=C.defaultdict(list)
    for k,X in D['ours'].items():
        P=PR[k[1]];m=P['m'][s];tk=P['m']['DeathKnight-Blood']
        for sp,t,hit,al,dm in batches(X,s):
            if not lo<=len(al)<=hi: continue
            ms=t*1000+m['B'];row=spat(P,ms);p=pos(m,ms);tp=pos(tk,ms)
            lost=min(dm/len(hit)*(len(al)-len(hit)),4*dm);dealt+=dm;tot+=lost;nt+=1
            o=order(m,ms);w=owner(m,ms)
            ph='?' if not row else 'after 6s' if row[1]>6 else 'stand 0-6s' if row[1]>=0 else 'draw -4..0' if row[1]>-4 else 'draw'
            rl=o[1]['role'] if o else 'none'
            y=d2(*p,*tp) if p and tp else -1
            c=(ph,(w[0] if w else '-'),rl)
            L_[c]+=lost;n[c]+=1;far[c].append(y)
            L_[('ph',ph)]+=lost;n[('ph',ph)]+=1
            L_[('own',w[0] if w else '-')]+=lost;n[('own',w[0] if w else '-')]+=1
            L_[('ord',rl)]+=lost;n[('ord',rl)]+=1
            yb='<6' if y<6 else '6-9' if y<9 else '9-12' if y<12 else '12-18' if y<18 else '18+'
            L_[('yd',yb)]+=lost;n[('yd',yb)]+=1
    print('==',s,nt,'lost %.1f%%'%(100*tot/(tot+dealt)))
    for z,v in sorted((z for z in L_.items() if len(z[0])==2),key=lambda z:(z[0][0],-z[1])): print('   %5.1f%% loss %4.0f%% batches'%(100*v/tot,100*n[z]/nt),z)
    for z,v in [z for z in L_.most_common() if len(z[0])==3][:14]: print('  %5.1f%% loss %4.0f%% batches yd %.0f'%(100*v/tot,100*n[z]/nt,S.median(far[z])),z)
