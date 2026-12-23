"""the rows of route 3 out of the two compiled outputs, as one migration"""
import re,collections as C
T=C.OrderedDict(); head={}
def rows(f):
    cur=None
    for l in open(f):
        l=l.rstrip('\n')
        m=re.match(r"INSERT INTO `?(\w+)`? (\([^)]*\)) VALUES ?(.*)$",l)
        if m:
            cur=m[1]; head[cur]=m[2]
            if m[3]: yield cur,m[3].rstrip(';').rstrip(','); cur=None
            continue
        if cur and l.startswith('('): yield cur,l.rstrip(';').rstrip(',')
        if l.endswith(';'): cur=None
for f in('enc','steps'):
    old=C.Counter(rows(f'/tmp/qu/o/g0.{f}.sql')); S=[]
    for r in rows(f'/tmp/qu/o/g.{f}.sql'):
        if old[r]: old[r]-=1; continue
        if r not in S: S.append(r)
    assert not +old,(+old)
    for t,v in S:
        if v not in T.setdefault(t,[]): T[t].append(v)
out=['-- Den of Nalorakk, the named Mythic Keystone route "early" (route 3): the guide den-of-nalorakk.guide compiled by tools/dungeon-guide/compile_dungeon_guide.py,',
 '-- the rows of this route alone. It is followed by the parties that name it: its `seconds` stand behind those of routes blood and wide.','']
for t,v in T.items():
    h=re.sub(r'(?<![`\w])(\w+)(?![`\w])',r'`\1`',head[t]) if '`' not in head[t] else head[t]
    w='`chain` BETWEEN 3010 AND 3330' if 'chain_stand' in t else '`route`=3'
    assert 'chain_stand' in t or '`route`' in h,(t,h)
    out+=[f'DELETE FROM `{t}` WHERE `map_id`=2825 AND {w};',f'INSERT INTO `{t}` {h} VALUES',',\n'.join(v)+';','']
B='/home/accoleon/wowmidnight/stacks/active/i1903qu/tree/sql/updates/characters/master/'
open(B+'2026_12_23_02_characters_bot_dungeon_route_den_early.sql','w').write('\n'.join(out).rstrip()+'\n'); print({t:len(v) for t,v in T.items()})
