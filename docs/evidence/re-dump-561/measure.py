#!/usr/bin/env python3
"""measure.py <dump.bin> <ondisk Wow.exe> [--fix out.exe]: per-section entropy / plaintext share / diff vs disk."""
import sys,struct,math,collections
def ent(b):
    if not b: return 0.0
    c=collections.Counter(b); n=len(b)
    return -sum(v/n*math.log2(v/n) for v in c.values())
def sections(d):
    lf=struct.unpack_from('<I',d,0x3c)[0]; ns=struct.unpack_from('<H',d,lf+6)[0]
    so=struct.unpack_from('<H',d,lf+20)[0]; t=lf+24+so; out=[]
    for i in range(ns):
        o=t+40*i; nm=d[o:o+8].rstrip(b'\0').decode(); vs,va,rs,rp=struct.unpack_from('<IIII',d,o+8)
        out.append((nm,vs,va,rs,rp,o))
    return lf,out
dump=open(sys.argv[1],'rb').read(); disk=open(sys.argv[2],'rb').read()
lf,secs=sections(dump); _,dsecs=sections(disk)
print(f'SizeOfImage={struct.unpack_from("<I",dump,lf+24+56)[0]:#x} dumplen={len(dump):#x}')
print('section VirtSize entropy plaintext4K% diff_vs_disk%')
res={}
for nm,vs,va,rs,rp,o in secs:
    m=dump[va:va+vs]
    ds=[s for s in dsecs if s[0]==nm][0]; dd=disk[ds[4]:ds[4]+min(ds[3],vs)]
    cmp_n=len(dd); diff=sum(1 for a,b in zip(m[:cmp_n],dd) if a!=b)/cmp_n*100 if cmp_n else 0
    pages=[m[i:i+4096] for i in range(0,len(m),4096)]
    pt=sum(1 for p in pages if ent(p)<7.2)/max(1,len(pages))*100
    print(f'{nm:8} {vs:10} {ent(m):6.3f} {pt:6.2f}% {diff:6.2f}% (diff over {cmp_n} B on-disk raw)')
    if nm=='.text':
        res=dict(pt=pt,pro=m.count(bytes.fromhex('48895C24')),cc=m.count(b'\xcc'*4),ent=ent(m))
print(f".text 48895C24 hits={res['pro']} CCCCCCCC hits={res['cc']}")
print(f"text_plaintext_share: {res['pt']:.2f}%")
if len(sys.argv)>4 and sys.argv[3]=='--fix':
    b=bytearray(dump)
    for nm,vs,va,rs,rp,o in secs:
        struct.pack_into('<II',b,o+16,vs,va)   # SizeOfRawData=VirtualSize, PointerToRawData=VA
    struct.pack_into('<I',b,lf+24+60,len(b) and struct.unpack_from('<I',b,lf+24+32)[0])  # SizeOfHeaders=SectionAlignment (headers fit)
    struct.pack_into('<I',b,lf+24+36,struct.unpack_from('<I',b,lf+24+32)[0])  # FileAlignment=SectionAlignment
    open(sys.argv[4],'wb').write(b); print('wrote',sys.argv[4])
