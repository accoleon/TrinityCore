"""The wave's stage file: five blood parties at +20, four at +21, five of 23320902 from its pull 11. mkstage.py RH.stage RN.stage OUT"""
import re,sys
def blocks(path):
    L=open(path).read().split('\n');res=[];start=0
    for e in [i for i,l in enumerate(L) if l.startswith('party ')]:
        stop=e+1
        while stop<len(L) and L[stop].startswith('  '): stop+=1
        body=[l for l in L[start:stop] if not l.startswith('#')];res.append((body,L[e].split(' ',1)[1].strip().split(',')));start=stop
    return res
rh,rn,out=sys.argv[1:4]
B=blocks(rh)[0];R=blocks(rn)[0]
assert 'keystone_route blood' in '\n'.join(B[0]) and 'log-23320902' in '\n'.join(R[0])
text=['# Fourteen keys: route blood at +20 (za to ze) and +21 (zf to zi) from the entrance, route log-23320902 at +20 (rzj to rzn) after its pull 11.']
def add(blk,cut,suf,level):
    t='\n'.join(blk[0])
    for n in blk[1]: t=re.sub(r'\b%s\b'%n,n[:-cut]+suf,t)
    t,c=re.subn(r'^  keystone 586 \d+','  keystone 586 %d'%level,t,flags=re.M);assert c==1,c
    text.extend([t.strip('\n'),''])
for i,l in enumerate('abcdefghi'): add(B,2,'z'+l,20 if i<5 else 21)
for l in 'jklmn': add(R,3,'rz'+l,20)
open(out,'w').write('\n'.join(text)+'\n')
