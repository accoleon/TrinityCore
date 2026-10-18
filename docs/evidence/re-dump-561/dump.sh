#!/bin/bash
# usage: dump.sh <slice> <phase>   read-only dump of Wow.exe image via /proc/<pid>/mem
S=${1:-re561}; PH=$2; C=wow-$S-client
cat > /tmp/dumper.py <<'PY'
import sys,struct,re,subprocess
ph=sys.argv[1]
pid=int(subprocess.check_output("pgrep -f 'Z:/game/_retail_/Wow.exe' | head -1",shell=True))
maps=open(f'/proc/{pid}/maps').read()
open(f'/state/maps-{ph}.txt','w').write(maps)
open(f'/state/loader-{ph}.txt','w').write(''.join(l for l in maps.splitlines(True) if 'oader' in l))
mem=open(f'/proc/{pid}/mem','rb',0)
rng=[(int(a,16),int(b,16),p) for a,b,p in re.findall(r'^(\w+)-(\w+) (\S+)',maps,re.M)]
def rd(a,n):
    try: mem.seek(a); return mem.read(n)
    except Exception as e: return None
base=0x140000000
assert rd(base,2)==b'MZ', 'no MZ at base'
h=rd(base,0x1000); lf=struct.unpack_from('<I',h,0x3c)[0]
soi=struct.unpack_from('<I',h,lf+24+56)[0]
print('pid',pid,'base',hex(base),'SizeOfImage',hex(soi))
out=open(f'/state/image-{ph}.bin','wb'); gaps=[]
for off in range(0,soi,0x10000):
    n=min(0x10000,soi-off); d=rd(base+off,n)
    if d is None or len(d)<n:
        # fall back page by page
        buf=bytearray()
        for po in range(0,n,0x1000):
            p=rd(base+off+po,min(0x1000,n-po))
            if p is None or len(p)<min(0x1000,n-po):
                p=bytes(min(0x1000,n-po)); gaps.append(base+off+po)
            buf+=p
        d=bytes(buf)
    out.write(d)
out.close()
# merge gaps
m=[]
for g in gaps:
    if m and m[-1][1]==g: m[-1][1]=g+0x1000
    else: m.append([g,g+0x1000])
open(f'/state/gaps-{ph}.txt','w').write('\n'.join(f'{a:#x}-{b:#x}' for a,b in m)+'\n')
print('gap ranges',len(m))
PY
docker cp /tmp/dumper.py $C:/tmp/dumper.py
docker exec --privileged $C python3 /tmp/dumper.py "$PH" || exit 1
docker exec --privileged $C sh -c "chown 1000:1000 /state/*-$PH*"
D=$(dirname "$(readlink -f "$0")")/../../../..   # stacks/active/<slice>/tree/docs/evidence/x/../../../.. = tree
ST=$(readlink -f "$D/client-state"); R=$(readlink -f "$D/re-dump")
mv $ST/image-$PH.bin $ST/maps-$PH.txt $ST/loader-$PH.txt $ST/gaps-$PH.txt $R/
sha256sum $R/image-$PH.bin
