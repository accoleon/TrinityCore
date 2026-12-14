# Insert `.bots give <bot> <flask item> 1` into each bot block whose reference player had a flask aura at the pull.
import json, re, sys
ref = json.load(open(sys.argv[1])); ci = json.load(open(sys.argv[2])); stage_in, stage_out = sys.argv[3], sys.argv[4]
FLASK_ITEM = {1235110: 241324, 1235111: 241327, 1235108: 241322, 1235057: 241321}
actor = {p['name']: str(p['actor_id']) for p in ref['players']}
lines = open(stage_in).read().split('\n'); out = []; label = None; added = []
for i, l in enumerate(lines):
    out.append(l)
    m = re.match(r'# reference-player: (.+)$', l)
    if m: label = m.group(1); continue
    b = re.match(r'bot (\S+) ', l)
    if b and label:
        a = ci.get(actor.get(label, ''), {})
        for au in a.get('auras', []):
            if au['id'] in FLASK_ITEM:
                out.append('  .bots give %s %d 1' % (b.group(1), FLASK_ITEM[au['id']])); added.append((label, b.group(1), au['name']))
        label = None
open(stage_out, 'w').write('\n'.join(out))
for x in added: print(*x)
