"""mkstage.py TREE OUT spec:strategy:letter:n ... - one solo bot a line on its own flat spot of Tanaris, from the +24 party's Feral or Arms block"""
import sys,re
T=open(sys.argv[1]+'/docs/evidence/i1903ea/den-key24.stage').read()
B={'f':'Tuflashor','a':'Tretrarreis','o':'Saedragliax'}
out=['# The +24 reference party\'s dealers alone on flat Tanaris spots (spots.txt); the letter before last names the rotation variant.','','defaults','  goal none','']
SP=iter(open(sys.argv[1]+'/docs/evidence/i1903kd/stages/spots.txt').read().split('\n'))
for a in sys.argv[3:]:
    sp,strat,let,n=a.split(':'); nm=B[sp]
    blk=re.search(r'^bot '+nm+r' .*?(?=^\S)',T+'\nend',re.M|re.S).group(0).rstrip()
    blk='\n'.join(l for l in blk.split('\n') if '259085' not in l)
    for i in range(int(n)):
        new=nm[:7]+let+chr(97+i)
        out+= [blk.replace(nm,new),'  at 1 '+next(SP),f'  .bots strategy {new} {strat}','']
open(sys.argv[2],'w').write('\n'.join(out))
