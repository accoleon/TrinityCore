#!/usr/bin/env python3
"""make_table.py EVIDENCE_DIR TREE > table.md: every entry of the talent audit of the two specializations, with the class script's
lines that name it and what the talent probe saw change when it was unlearned (stats that drift by themselves left out)."""
import json, pathlib, re, sys
ev, tree = map(pathlib.Path, sys.argv[1:3])
CORRECTED = {
 280719: 'unlearned at login as a retired talent, and without a script', 319175: 'combo points did not scale it', 185313: 'granted no stealth stance',
 196912: 'stored no combo points', 1268939: 'missing', 382528: 'missing', 382524: 'missing', 382511: 'missing', 441367: 'missing', 426591: 'echo missing',
 1265952: 'missing', 441423: 'Subtlety part missing', 441146: 'Subtlety part missing', 441274: 'Subtlety part missing', 428486: 'missing', 58423: 'missing',
 462620: 'never critically struck, coefficient doubled', 381726: 'Overloads of Earthquake and Elemental Blast at the wrong size', 462862: 'missing',
 1270450: 'missing', 1259471: 'its Lava Bursts did not overload', 114050: 'its Lava Bursts did not overload'}
NOTE = {185314: 'script on its aura 1271702, read', 382508: "works from data on Shadow Dance's effect 8, read; it acts without the talent too",
 448861: 'works from data: the bot knows and casts 443454'}
NONE = {321076, 321077, 321078, 321079, 1229376}
OPEN = {443425: "Spiritwalker's Momentum is not implemented", 1279819: 'the health while the Earth Elemental stands is not implemented',
 114018: 'the party part has no script'}
for title, audit, probe, script in (('Subtlety', 'rogue-subtlety', 'talentprobe-Tethouaa', 'spell_rogue.cpp'), ('Elemental', 'shaman-elemental', 'talentprobe-Gougloraa', 'spell_shaman.cpp')):
    seen = {}
    for line in open(ev / f'{probe}.jsonl'):
        d = json.loads(line)
        seen[d['spell']] = [k for k in d['diff'] if k not in d['not_restored'] and not k.endswith('.known') and not k.startswith('aura_type.')]
    code = (tree / 'src/server/scripts/Spells' / script).read_text().split('\n')
    rows, count = [], {}
    for line in open(ev / 'audit' / f'{audit}.txt'):
        m = re.match(r'(\d+)\s+(.+?)\s{2,}(\S+)\s+(\S+)\s', line)
        if not m: continue
        spell, name, kind, status = int(m[1]), m[2], m[3], m[4]
        lines = [str(i + 1) for i, l in enumerate(code) if re.search(rf'\b{spell}\b', l)][:3]
        changed = seen.get(spell, [])
        if spell in CORRECTED: r = 'wrong or missing, corrected: ' + CORRECTED[spell]
        elif spell in OPEN: r = 'missing: ' + OPEN[spell]
        elif spell in NOTE: r = NOTE[spell]
        elif spell in NONE: r = 'no effect here'
        elif status == 'script': r = 'script, read'
        elif changed: r = 'works from data, probe'
        elif status == 'core': r = 'works from data, read'
        elif lines: r = 'used by another script, read'
        else: r = 'unproven: no script, no change seen by the probe'
        g = r.split(':')[0].split(' on ')[0]; count[g] = count.get(g, 0) + 1
        rows.append(f"| {name} {spell} | {kind} | {', '.join(f'{script}:{l}' for l in lines) or '-'} | {', '.join(changed[:3]) + (f' and {len(changed) - 3} more' if len(changed) > 3 else '') or '-'} | {r} |")
    print(f"\n## {title}: {len(rows)} entries\n\n" + '\n'.join(f'- {k}: {v}' for k, v in sorted(count.items())))
    print('\n| entry | kind | our script | changed when unlearned | result |\n|---|---|---|---|---|\n' + '\n'.join(rows))
