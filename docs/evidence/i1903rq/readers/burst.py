import pickle,sys,statistics as st; sys.path.insert(0,'.'); import lib
S=lib.load('rg.pkl'); G={'log':[S['26968381'],S['22980036']],'+20':[S[k] for k in sorted(S) if k[:3]=='rga'],'+24':[S[k] for k in sorted(S) if k[:3]=='rgb']}
M={'Subtlety':(121471,),'Arms':(107574,167105,446035)}
for g,ss in G.items():
    for sp,ms in M.items():
        for m in ms:
            v=[];n=0;mb=[]
            for x in ss:
                for a,b in lib.spans([i for i in x.trash if len(x.alive[i])>=8],6):
                    if b-a<12: continue
                    n+=1; c=[t for t,s in x.s['c'][sp] if s==m]; u=[t for t in c if a-6<=t<=b]
                    if u: v.append(u[0]-a)
                    else: mb.append((round(a-max([t for t in c if t<a],default=-999)),round(b-a), round(min([y[0] for y in x.boss if y[0]>a],default=9999)-a)))
            print(g,sp,m,f'{len(v)}/{n} median after 8 alive {st.median(v):.0f}','| misses (since last, wave s, to boss):',mb[:14])
