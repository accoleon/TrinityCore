"""pull10.py: the gathers that hold route pull 10 with the six Yearlings, party run 6 beside the two waves: a death, a wipe, by an enraged Matriarch; then every later gather."""
from lib import *
from causes import cause
for lab, sets in (('party run 6', ('p6',)), ('wave 1', ('w1',)), ('wave 2', ('w2',)), ('waves', ('w1', 'w2'))):
    g = [x for x in G(*sets) if not x['boss']]
    for name, v in (('pull 10 with six Yearlings', [x for x in g if 10 in x['pulls'] and sum(y[2] == 241809 for y in x['met'].values()) >= 5]), ('first', [x for x in g if x['i'] == 0]), ('later, before pull 16', [x for x in g if x['i'] and max(x['pulls'], default=0) < 16]), ):
        print(f"{lab:12} {name:28} n {len(v):3} met median {med([len(x['met']) for x in v])} with a death {sum(bool(x['deaths']) for x in v)} wipes {sum(x['wipe'] for x in v)} enraged Matriarch {sum(bool(x['deaths']) and cause(x)[0] == 'enraged Matriarch' for x in v)}")
