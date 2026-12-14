import json, re, sys
ref = json.load(open(sys.argv[1]))
ci = json.load(open(sys.argv[2]))[sys.argv[3]]
stage = open(sys.argv[4]).read()
stats = {l.split()[0]: l for l in open(sys.argv[5]) if l.strip()}
suffix = sys.argv[6]
label_bot = re.findall(r'# reference-player: (.+)\nbot (\S+)', stage)
cinames = {}
for p in ci['players']:
    pass
RAID = {1459: 'AI', 1126: 'MotW', 6673: 'BS', 462854: 'Sky', 21562: 'Fort', 465: 'Devo', 1296934: 'FotD'}
# CombatantInfo raw by name -> auras
byname = {p['name']: p for p in ci['players']}
names = json.load(open(sys.argv[7])) if len(sys.argv) > 7 else {}
print("%-22s %-13s %-18s %-26s %-26s %s" % ("reference player", "bot", "raid buffs (ref)", "ref prim/crit/hst/mst/vrs", "bot prim/crit/hst/mst/vrs", "ref consumables"))
for p in ref['players']:
    lab = p['name']; bot = [b for l, b in label_bot if l == lab and b.endswith(suffix)]
    if not bot: continue
    bot = bot[0]; s = p['stats']
    line = stats.get(bot, '')
    m = re.search(r'str (\d+) agi (\d+) sta \d+ int (\d+)', line); r = re.search(r'crit (\d+) .*?haste (\d+) .*?mastery (\d+) .*?vers (\d+)', line)
    prim = {'Strength': 0, 'Agility': 1, 'Intellect': 2}[s['primary']]
    bp = m.group(prim + 1) if m else '?'
    cip = names.get(str(p['actor_id']))
    auras = cip['auras'] if cip else []
    ids = {a['id'] for a in auras}
    rb = ' '.join(n for i, n in RAID.items() if i in ids)
    cons = ', '.join(sorted({'%s %d' % (a['name'], a['id']) for a in auras if a['name'] and any(k in a['name'] for k in ('Flask', 'Fed', 'Augment', 'Potion', 'Oil', 'Bronze'))}))
    print("%-22s %-13s %-18s %-26s %-26s %s" % (lab, bot, rb, "%d/%d/%d/%d/%d" % (s['primary_value'], s['crit'], s['haste'], s['mastery'], s['versatility']),
          "%s/%s/%s/%s/%s" % ((bp,) + (r.groups() if r else ('?',) * 4)), cons))
