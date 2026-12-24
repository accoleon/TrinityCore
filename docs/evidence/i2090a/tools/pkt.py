import struct,sys,re
T='/home/accoleon/wowmidnight/stacks/active/i2090a/tree/src/server/game/Server/Protocol/Opcodes.h'
names={}
for m in re.finditer(r'^\s*((?:CMSG|SMSG)_\w+)\s*=\s*(0x[0-9A-Fa-f]+)',open(T).read(),re.M): names[(m[1][:4],int(m[2],16))]=m[1]
def read(p):
    d=open(p,'rb').read(); o=0
    if d[:3]==b'PKT': o=66+ (0)
    i=o; out=[]
    if d[:3]==b'PKT':
        # find first header
        i=min(x for x in (d.find(b'CMSG',3),d.find(b'SMSG',3)) if x>=0)
    while i+44<=len(d):
        di,cid,tick,ol,ln=struct.unpack_from('<4sIIII',d,i); i+=20+ol
        if di not in(b'CMSG',b'SMSG'): raise SystemExit(f'bad header at {i}: {di}')
        op,=struct.unpack_from('<I',d,i); body=d[i+4:i+ln]; i+=ln
        di=di.decode(); out.append((di,cid,tick,names.get((di,op),hex(op)),body))
    return out
if __name__=='__main__':
    ps=read(sys.argv[1]); t0=ps[0][2]
    for di,cid,t,n,b in ps:
        print(f'{(t-t0)/1000:8.3f} {cid} {n} {len(b)}')
