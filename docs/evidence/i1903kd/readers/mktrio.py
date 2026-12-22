"""mktrio.py TREE OUT letter:strategy:n ... - trios (Arms, Outlaw, Feral of the +24 party, one party) on flat Tanaris spots (spots.txt); the letter before last names the rotation variant"""
import sys,re
T=open(sys.argv[1]+'/docs/evidence/i1903ea/den-key24.stage').read(); SP=iter(open(sys.argv[1]+'/docs/evidence/i1903kd/stages/spots.txt').read().split('\n'))
out=["# The +24 reference party's three damage dealers on flat Tanaris spots; the letter before last names the rotation variant.",'','defaults','  goal none','']
for a in sys.argv[3:]:
    let,strat,n=a.split(':')
    for i in range(int(n)):
        x,y,z=next(SP).split(); names=[]
        for k,nm in enumerate(('Tretrarreis','Saedragliax','Tuflashor')):
            blk=re.search(r'^bot '+nm+r' .*?(?=^\S)',T+'\nend',re.M|re.S).group(0).rstrip(); new=nm[:7]+let+chr(97+i); names.append(new)
            out+=['\n'.join(l for l in blk.replace(nm,new).split('\n') if '259085' not in l),f'  at 1 {float(x)+k:.2f} {y} {z}',f'  .bots strategy {new} {strat}','']
        out+=['party '+','.join(names),'']
open(sys.argv[2],'w').write('\n'.join(out))
