"""Every spell a native rotation casts, its rows' defensive conditions, tooltip, effects and server scripts."""
import re,glob,subprocess,json,collections,sys,os
T='/home/accoleon/wowmidnight/stacks/active/i1903fr/tree/'
R=T+'contrib/bots/rotations/'
def expand(path,args=()):
    out=[]
    for l in open(path):
        l=l.rstrip('\n')
        if l.strip().startswith('#') : continue
        for i,a in enumerate(args,1): l=re.sub(r'\$%d\b'%i,a,l)
        m=re.match(r'include\s+(\S+)(.*)',l.strip())
        if m: out+=expand(R+m[1],m[2].split()); continue
        out.append(l)
    return out
sp=collections.defaultdict(lambda:collections.defaultdict(list))
for f in sorted(glob.glob(R+'native/*.dsl')):
    s=os.path.basename(f)[:-4]
    if s.startswith('1000') : continue
    for l in expand(f):
        m=re.match(r'(when .*?|.*?)->\s*cast\s+(\d+)\s*(.*)',l)
        if m: sp[int(m[2])][s].append((m[1],m[3]))
json.dump({k:{a:b for a,b in v.items()} for k,v in sp.items()},open('/tmp/i1903fr/casts.json','w'))
print(len(sp),'spells')
