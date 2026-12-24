#!/usr/bin/env python3
"""upd.py <char> <label> <pet index> <mask width> <mask bits a,b,..> <payload hex>: send one StableInfo update whose
only content is one StablePetInfo update, and print the fields of pets 1 and 2 that changed in the client."""
import sys,json,subprocess,os,time
R='/home/accoleon/wowmidnight'; L=R+'/stacks/active/i2090b/logs/worldserver/'
c,label,idx,w,bits,pay=sys.argv[1],sys.argv[2],int(sys.argv[3]),int(sys.argv[4]),sys.argv[5],sys.argv[6]
def rec(s):
    o=subprocess.run([R+'/tools/observe/observe','i2090b','wth','eval',c,f"local p=C_StableInfo.GetStablePetInfo({s}) if not p then return 'none' end local r={{}} for k,v in pairs(p) do if type(v)~='table' then r[k]=v end end return r"],capture_output=True,text=True,cwd=R).stdout
    for l in o.splitlines():
        if l.startswith('{'):
            v=json.loads(l)['results'][0]; return v if isinstance(v,dict) else {'record':v}
    return {'noreply':o[-200:]}
def pack(fields):
    s=''.join(format(v,f'0{n}b') for v,n in fields); s+='0'*(-len(s)%8)
    return bytes(int(s[i:i+8],2) for i in range(0,len(s),8))
m=1
for b in bits.split(','): m|=1<<int(b)
n=int(os.environ.get('PETS','2'))
raw=pack([(3,3),(n,32),(1<<idx,n)])+pack([(m,w)])+bytes.fromhex(pay)+bytes(int(os.environ.get('PAD','16')))
old=[rec(1),rec(2)]
open(L+'stupdate','w').write(raw.hex()); open(L+'sttouch','w').close()
t=time.time()
while os.path.exists(L+'sttouch') and time.time()-t<5: time.sleep(.1)
time.sleep(1); new=[rec(1),rec(2)]; os.remove(L+'stupdate')
d=[{k:[a.get(k),b.get(k)] for k in sorted(set(a)|set(b)) if a.get(k)!=b.get(k)} for a,b in zip(old,new)]
line=f"{label} pet{idx} width={w} bits={bits} payload={pay} -> slot1 {json.dumps(d[0])} slot2 {json.dumps(d[1])}"
print(line); open(R+'/stacks/active/i2090b/tree/docs/evidence/i2090b/update-probe.txt','a').write(line+'\n')
