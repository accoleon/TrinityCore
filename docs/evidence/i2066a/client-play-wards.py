# Three wards of 86861, one click each. The character name in cl.py is Wardclim for this play.
from cl import *
for _ in range(20):
    if ev('return C_Spell and SetBinding and 1 or 0')==1: break
    time.sleep(3)
time.sleep(3); init(); go(-363,-1036,715.2); time.sleep(2); accept('Amarakk','Herding'); time.sleep(1); print(obj(86861))
for i,(x,y,z) in enumerate([(-457,-1224,696.2),(-400,-1162,698.6),(-463,-1154,697)]):
    go(x,y,z); time.sleep(1.5); tar("Ward of the Shul'ka"); shot(f'e-ward{i}-before'); key('f'); time.sleep(5); print('ward',obj(86861)); shot(f'e-ward{i}')
