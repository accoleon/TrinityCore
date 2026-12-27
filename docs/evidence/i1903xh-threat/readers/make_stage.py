"""make_stage.py ENTRANCE.stage STAIRS.stage OUT: the first party of each file fourteen times: at the entrance (names end in xa to xn), and with the pulls 1 to 35 of the
route dead, before the stairs and the causeway (ya to yn), its cooldown lines as in the file."""
import re,sys
def party(path):
    t=open(path).read(); m=re.search(r'^party (\S+)\n(?:[ ].*\n)*',t,re.M); names=m.group(1).split(','); bots=[re.search(rf'^bot {n} .*\n(?:[ ].*\n)*',t,re.M).group(0) for n in names]
    return names,bots,m.group(0)
out=[f'# Twenty-eight parties at +21 on route log-22980036, fourteen at the entrance and fourteen before the stairs (pull 36): readers/make_stage.py.\n']
for path,first in((sys.argv[1],'x'),(sys.argv[2],'y')):
    names,bots,p=party(path); p=re.sub(r'pulls_done \d+','pulls_done 35',p).replace('cleared 3207\n','cleared 3207,3208\n')
    for i in range(14):
        text='\n'.join(bots)+'\n'+p
        for n in names: text=text.replace(n,n[:-2]+first+chr(97+i))
        out.append(text)
open(sys.argv[3],'w').write('\n'.join(out))
