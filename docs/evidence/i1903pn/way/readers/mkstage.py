# set.stage: 8 copies, under new names, of one party block of a stage file, from the entrance.   python3 mkstage.py SOURCE > set.stage
import re,sys
src=sys.argv[1]
s=open(src).read().split('\n'); a=next(i for i,l in enumerate(s) if l.startswith('party ') and 'Dekeivliapa' in l)
end=next(i for i in range(a,len(s)) if 'keystone_route' in s[i]); p='\n'.join(s[:end+1])
names=re.findall(r'^bot (\S+)',p,re.M)
for suf in 'abcdefgh':
    txt=p
    for nm in names: txt=re.sub(r'\b'+nm+r'\b',nm[:-2]+'q'+suf,txt)
    print(txt+'\n')
