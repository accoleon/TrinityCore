import sys; sys.path.insert(0,'/tmp/i1903cn')
from expo2 import *
ex,big,ch=run_([("/tmp/i1903cn/w1.sqlite","/tmp/i1903cn/supw1.txt")],5)
summ(ex,ch)
for e in ex: print({k:v for k,v in e.items() if k not in('c','g','t')})
