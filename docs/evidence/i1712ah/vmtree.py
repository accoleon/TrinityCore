import re,struct,sys
b=open(sys.argv[1],'rb').read()
for m in re.finditer(rb'FILE[0-9A-F]{8}\.xxx',b):
    o=m.start()
    nl=struct.unpack_from('<I',b,o-4)[0]
    if nl!=len(m.group()): continue
    s=o-62
    fl,adt,id_=struct.unpack_from('<BBI',b,s)
    if not fl&4 and not fl&1:
        pass
    pos=struct.unpack_from('<3f',b,s+6); rot=struct.unpack_from('<3f',b,s+18); sc=struct.unpack_from('<f',b,s+30)[0]
    lo=struct.unpack_from('<3f',b,s+34); hi=struct.unpack_from('<3f',b,s+46)
    print(m.group().decode(),'flags',fl,'pos',[round(v,1) for v in pos],'rot',[round(v,1) for v in rot],'scale',round(sc,2),'bound',[round(v) for v in lo],[round(v) for v in hi])
