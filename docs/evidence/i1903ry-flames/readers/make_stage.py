#!/usr/bin/env python3
"""make_stage.py I1903RP.stage OUT: fourteen parties from the stage file of i1903rp (last gather before Loa Speaker Nanea, cooldowns as the logged groups had
them left): five of 24953478, two of 23320902, three of 24460440 at +20, four of blood at +21, with new names."""
import re,sys
src=re.sub(r'(?m)^#.*\n','',open(sys.argv[1]).read())
blocks=re.split(r'(?m)^(?=(?:bot|party) )',src); parties=[]; bots=[]
for b in blocks:
    if b.startswith('bot '): bots.append(b.rstrip('\n'))
    elif b.startswith('party '): parties.append((re.search(r'(?m)^  keystone_route (\S+)',b)[1],bots+[b.rstrip('\n')])); bots=[]
text=['# Fourteen parties before the last gather in front of Loa Speaker Nanea: see readers/make_stage.py.','']
n=0
for route,count,level in (('log-24953478',5,20),('log-23320902',2,20),('log-24460440',3,20),('blood',4,21)):
    body='\n\n'.join(next(p for r,p in parties if r==route))
    names=re.findall(r'(?m)^bot (\S+) ',body)
    for _ in range(count):
        one=re.sub(r'(?m)^(  keystone 586) \d+',rf'\1 {level}',body)
        for o in names: one=re.sub(rf'\b{o}\b',o[:-3]+'ry'+'abcdefghijklmn'[n],one)
        text+=[one,'']; n+=1
open(sys.argv[2],'w').write('\n'.join(text)+'\n')
