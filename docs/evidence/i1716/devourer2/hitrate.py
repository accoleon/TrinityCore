import subprocess,sys,re
out=subprocess.run(['python3','/tmp/i1716dv/vr.py',sys.argv[1],sys.argv[2],sys.argv[3]],capture_output=True,text=True).stdout
print(out)
for tag in ('1214595','1213649'):
    r=[min(20,int(re.search(r'ticks=\s*(\d+)',l).group(1))) for l in out.splitlines() if tag in l]
    if r: print(tag, 'channels',len(r),'hits',sum(r),'of',20*len(r),'= %.2f'%(sum(r)/(20*len(r))))
