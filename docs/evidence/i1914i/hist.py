import re,subprocess,collections,sys
P='/home/accoleon/.claude-personal/jobs/dfafac33/tmp/perfzbj/'
W=P+'worldserver'
base=0x55ed0e9fe000; off=0x111d000
segs=[]
for l in subprocess.run(['readelf','-lW',W],capture_output=True,text=True).stdout.splitlines():
    p=l.split()
    if p and p[0]=='LOAD': segs.append((int(p[1],16),int(p[2],16),int(p[4],16)))
H=collections.Counter();tot=0
for l in open(P+'ips.txt'):
    a=int(l.split()[0],16);tot+=1
    o=a-base+off
    for s,v,n in segs:
        if s<=o<s+n: H[o-s+v]+=1;break
print('samples',tot)
nm=[]
for l in subprocess.run(['nm','-CS',W],capture_output=True,text=True).stdout.splitlines():
    p=l.split(None,3)
    if len(p)==4 and p[2] in 'tTwW': nm.append((int(p[0],16),int(p[1],16),p[3]))
for pat in sys.argv[2:]:
    for a,n,name in nm:
        if re.search(pat,name):
            t=sum(H.get(x,0) for x in range(a,a+n))
            if t<int(sys.argv[1]): continue
            print('##',name[:110],t,f'{100*t/tot:.2f}%',n)
            for l in subprocess.run(['objdump','-d','--no-show-raw-insn','-C',f'--start-address={a}',f'--stop-address={a+n}',W],capture_output=True,text=True).stdout.splitlines():
                m=re.match(r'\s*([0-9a-f]+):\t(.*)',l)
                if m:
                    k=H.get(int(m[1],16),0)
                    print(f'{k:4d} {m[1]} {m[2][:110]}')
