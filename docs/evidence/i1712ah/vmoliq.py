import struct,glob,sys,os
want=set(int(a) for a in sys.argv[2:])
for f in glob.glob(sys.argv[1]):
    b=open(f,'rb').read()
    i=b.find(b'LIQU')
    while i!=-1:
        sz=struct.unpack_from('<I',b,i+4)[0]
        if sz>0 and i+8+24<=len(b):
            tx,ty,cx,cy,cz,t=struct.unpack_from('<IIfffI',b,i+8)
            if t in want:
                print(os.path.basename(f),i,tx,ty,round(cx,1),round(cy,1),round(cz,1),t, os.path.getsize(f))
        i=b.find(b'LIQU',i+4)
