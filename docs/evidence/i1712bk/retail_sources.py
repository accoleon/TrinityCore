import json, sys, collections
# usage: wcl-ref events 3421 --difficulty raid-finder --ability 1290336,1308122,1289201,1293295,1289994,1292807 --limit 0 --json
#        | python3 retail_sources.py
# Per Eternal Venom 1290336 event of the reference kill: casts by caster and the source event (damage/applydebuff/cast of a
# source spell) on the same player within 60 ms; applies (applydebuff/applydebuffstack) by source and whether a 1290336 cast
# of that player lies within 60 ms.
SRC = {1308122: 'Venomous Emergence', 1289201: 'Caustic Globule', 1293295: 'Corrosive Spit', 1289994: 'Caustic Deluge splash',
       1292807: 'Stir the Depths'}
tl = [e for e in json.load(sys.stdin)['kills'][0]['events']]
def near(e, types):
    return sorted({SRC[x['ability']] for x in tl if abs(x['t_s'] - e['t_s']) <= 0.06 and x['type'] in types
                   and x['ability'] in SRC and x.get('target') == e.get('target')})
casts, grants = collections.Counter(), collections.Counter()
for e in tl:
    if e['ability'] != 1290336:
        continue
    if e['type'] == 'cast':
        casts[(e['source'], ', '.join(near(e, ('damage', 'applydebuff', 'cast'))) or 'none')] += 1
    elif e['type'] in ('applydebuff', 'applydebuffstack'):
        c = any(x['ability'] == 1290336 and x['type'] == 'cast' and abs(x['t_s'] - e['t_s']) <= 0.06 and x.get('target') == e.get('target') for x in tl)
        grants[(', '.join(near(e, ('damage', 'applydebuff'))) or 'none', 'aura source ' + e['source'], 'with a cast' if c else 'no cast')] += 1
print('1290336 casts by caster and co-located source event:')
for k, v in casts.most_common(): print(f'  {v:4d}  {k[0]:16s} {k[1]}')
print('1290336 applies (applydebuff + applydebuffstack) by source:')
for k, v in grants.most_common(): print(f'  {v:4d}  {k[0]:24s} {k[1]:20s} {k[2]}')
