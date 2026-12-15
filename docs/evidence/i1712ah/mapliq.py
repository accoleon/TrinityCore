import struct,sys,glob,os
for f in sorted(glob.glob(sys.argv[1])):
    b=open(f,'rb').read()
    h=struct.unpack_from('<4s10I',b,0)
    lo,ls=h[7],h[8]
    name=os.path.basename(f)
    if not lo:
        print(name,'no liquid section'); continue
    mg,fl,tf,lt,ox,oy,w,hh,lvl=struct.unpack_from('<4sBBHBBBBf',b,lo)
    s=f'{name} liquid flags={fl} typeflags={tf} type={lt} off=({ox},{oy}) size={w}x{hh} level={lvl:.2f}'
    p=lo+16
    if not fl&1:
        ents=struct.unpack_from('<256H',b,p); p+=512
        fls=struct.unpack_from('<256B',b,p); p+=256
        s+=f' entries={sorted(set(ents))} flags={sorted(set(fls))}'
    if not fl&2:
        hs=struct.unpack_from(f'<{w*hh}f',b,p)
        s+=f' heights {min(hs):.2f}..{max(hs):.2f}'
    print(s)
