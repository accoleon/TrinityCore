import pickle,sys,os
for D in sys.argv[1:]:
    for k in ('aa','ab','ac','ad','ba','bb','bc','bd'):
        P=pickle.load(open(f'{D}/{k}.pkl','rb'));b=[]
        for e in P['ev']:
            if e[2]=='pull' and e[3]=='chain' and e[4].get('result')=='begin': b.append(e[0])
        r=[(round(x),sum(1 for y in b if 0<=y-x<5)) for i,x in enumerate(b) if (i==0 or x-b[i-1]>5)]
        r=[z for z in r if z[1]>2]
        for t,n in r:
            why={(e[4].get('why'),e[4].get('jailer_fights'),e[4].get('result')) for e in P['ev'] if e[2]=='pull' and e[3]=='chain' and t-1<=e[0]<=t+5 and e[4].get('result') in('skip','jail_leave')}
            lo=[(round(e[0],1),e[4].get('result'),e[4].get('death_s')) for e in P['ev'] if e[2]=='pull' and e[3]=='leftover' and t-3<=e[0]<=t+4]
            print(os.path.basename(os.path.dirname(D)) or D,k,t,n,why,lo)
