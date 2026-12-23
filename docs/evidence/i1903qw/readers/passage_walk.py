import sys,math
sys.path.insert(0,'/tmp/qw/x/r'); import mj
for d in('qr','qf'):
  for P in mj.load(f'/tmp/qw/{d}/p'):
    mem=P['mem']; T={}; tr=[(e[0],e[1],e[5],e[6]) for e in P['ev'] if e[1] in mem and e[5] is not None]
    for e in P['ev']:
        x=e[4]
        if e[2]=='controller' and x.get('kind')=='passage' and x.get('state')=='issued': T.setdefault((x['passage'],'o'),e[0])
        if e[2]=='passage' and e[3]=='step': T.setdefault((x['passage'],x['step']),e[0])
        if e[2]=='passage' and e[3]=='result': T.setdefault((x['passage'],'r'),e[0])
    for n,(sx,sy),(ex,ey) in((1,(4590,-4906),(4643,-4914)),(2,(4780,-4868),(4833.5,-4857.5))):
        if (n,'o') not in T or (n,'r') not in T: continue
        a,b=T[n,'o'],T[n,'r']; arr={};out={};st={}
        for t,g,x,y in tr:
            if a-1<=t<=a+1 and g not in st: st[g]=math.dist((x,y),(sx,sy))
            if a<=t<=b+20:
                if g not in arr and x>=sx-4: arr[g]=round(t-a,1)
                if g not in out and x>=ex-4: out[g]=round(t-a,1)
        nx=next((e[0] for e in P['ev'] if e[0]>b and e[2]=='pull' and e[3]=='engaged'),b)
        print(d,P['s'],P['lv'],'passage',n,'take',round(T.get((n,'take'),0)-a,1),'end',round(b-a,1),'| at start',{mem[g][:4]:v for g,v in arr.items()},'| at end',{mem[g][:4]:v for g,v in out.items()},'| yd at order',{mem[g][:4]:round(v) for g,v in st.items()},'| next engaged',round(nx-a,1))
