"""make_stage.py BLOOD.stage LOG.stage FIRST COUNT: COUNT parties of each stage from letter FIRST on: v? on route blood, w? on route log-22980036."""
import re,sys
N='Morvik|Mabreda|Menvar|Mogrun|Mirelda'
def block(p,suf):
    s=open(p).read();ps=[m.start() for m in re.finditer(r'^bot Morvik',s,re.M)]
    return s[:ps[0]],s[ps[0]:ps[1]]
a,n=ord(sys.argv[3]),int(sys.argv[4]);print('# Den of Nalorakk at +21 from the entrance: the party of log 26968381 on the routes blood and log-22980036.\n')
for p,l in((sys.argv[1],'v'),(sys.argv[2],'w')):
    b=block(p,0)[1];old=re.search(r'^bot Morvik(\w\w)',b,re.M)[1]
    for i in range(n): print(re.sub(rf'\b({N}){old}\b',lambda m:m[1]+l+chr(a+i),b).rstrip()+'\n')
