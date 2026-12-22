import re,sys
src=open('/home/accoleon/wowmidnight/stacks/active/i1903lu/tree/docs/evidence/i1903la/readers/fetch.py').read()
src=re.sub(r'KIND=\[.*?\]\n','KIND=[("Casts","Friendlies"),("Healing","Friendlies"),("Buffs","Friendlies"),("Debuffs","Enemies")]\n',src)
src=src.replace('.pkl"','_fr.pkl"')
exec(src)
