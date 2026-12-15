import re,sys
# usage: suffix.py SRC SUFFIX [--worldstate] -> stdout
src,sfx=sys.argv[1],sys.argv[2]
t=open(src).read()
names=re.findall(r'^bot (\S+)',t,re.M)
for n in sorted(names,key=len,reverse=True):
    new=n[:12-len(sfx)]+sfx
    t=re.sub(r'(?<![A-Za-z])'+n+r'(?![A-Za-z])',new,t)
if '--worldstate' in sys.argv and 'worldstate 31740' not in t:
    t=re.sub(r'(\n  cleared [^\n]*)',r'\1\n  worldstate 31740 5',t,count=1)
print(t)
