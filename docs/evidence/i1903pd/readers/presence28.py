import replay as R, scat as S
ALL=R.load('no','nb','mj'); R.health(ALL); old=(104463,341486,808e3)
H=[f for f in ALL if R.judged(f) and any(t[1]==250478 for t in R.targets(f))]
print('row scatter | per gather: recorded squares, projected | sum, ratio')
for row,s in ((341e3,'1.0'),(235e3,'1.0'),(341e3,'0.35'),(480e3,'0.35'),(530e3,'0.35')):
    L=S.libs[s]; R.SEED[250478]=(old[0],row,old[2]); a=b=0; o=[]
    for f in H:
        L.constants(1,1,1,1e9); p=R.project(L,f)[1][1]; m=R.measured(f)[1]; a+=m; b+=p; o.append('%s+%d %.3f/%.3f'%(f['src'],f['level'],m,p))
    print(int(row),s,'|',' '.join(o),'| %.3f %.3f = %.2f'%(a,b,a/b))
