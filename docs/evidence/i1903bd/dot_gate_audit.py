#!/usr/bin/env python3
"""Audit every `dot_still_running(X)` gate in the rotation DSLs: the aura id the gate read before (X itself when X
applies a periodic damage aura, else none) against the id BotDotAura::Resolve reaches through the trigger effects
(TRIGGER_SPELL 64, TRIGGER_MISSILE 32, 142, 148) of the client SpellEffect data. Prints every gate; `*` marks the ids
that resolve differently. Usage: dot_gate_audit.py <tree> <wowdb2>"""
import json, re, subprocess, sys
from pathlib import Path

tree, wowdb2 = Path(sys.argv[1]), sys.argv[2]
PERIODIC = {3, 53, 89}
TRIGGERS = {32, 64, 142, 148}
cache = {}

def effects(sid):
    if sid not in cache:
        out = subprocess.run([wowdb2, '--json', 'find', 'SpellEffect', '--where', f'SpellID={sid}'],
                             capture_output=True, text=True).stdout
        try:
            data = json.loads(out)
        except json.JSONDecodeError:
            data = []
        rows = data.get('rows', data) if isinstance(data, dict) else data
        cache[sid] = rows
    return cache[sid]

def name(sid):
    out = subprocess.run([wowdb2, '--json', 'get', 'SpellName', '--id', str(sid)], capture_output=True, text=True).stdout
    try:
        d = json.loads(out)
        d = d.get('row', d) if isinstance(d, dict) else d
        return d.get('Name', d.get('Name_lang', '?'))
    except Exception:
        return '?'

def periodic(sid):
    return any(int(r.get('EffectAura', 0) or 0) in PERIODIC for r in effects(sid))

def resolve(sid, depth=3):
    level, seen = [sid], {sid}
    for _ in range(depth + 1):
        nxt = []
        for s in level:
            if not effects(s):
                continue
            if periodic(s):
                return s
            for r in effects(s):
                t = int(r.get('EffectTriggerSpell', 0) or 0)
                if int(r.get('Effect', 0) or 0) in TRIGGERS and t and t not in seen:
                    seen.add(t); nxt.append(t)
        level = nxt
    return 0

gates = {}
for f in sorted((tree / 'contrib/bots/rotations').rglob('*.dsl')):
    for i, line in enumerate(f.read_text().splitlines(), 1):
        for m in re.finditer(r'dot_still_running\((\d+)\)', line):
            gates.setdefault(int(m.group(1)), []).append(f'{f.name}:{i}')

print(f'{"gate":>8} {"before":>8} {"after":>8}  name / rows')
changed = 0
for sid in sorted(gates):
    before = sid if periodic(sid) else 0
    after = resolve(sid)
    mark = '*' if before != after else ' '
    changed += before != after
    print(f'{mark}{sid:>7} {before:>8} {after:>8}  {name(sid)}: {", ".join(gates[sid])}')
print(f'{len(gates)} gate ids, {changed} resolve differently')
