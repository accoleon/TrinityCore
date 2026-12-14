#!/usr/bin/env python3
"""Per-copy Frost Death Knight table: damage per second against the reference player, active time, casts and per-cast
of the lost abilities, idle seconds by reason (idle.py's split), from telemetry --json files and the slice's events DB.

usage: summary.py SQLITE LABEL:ENC:JSON [...]
"""
import json, sqlite3, statistics, subprocess, sys, os
db = sys.argv[1]
here = os.path.dirname(os.path.abspath(__file__))
rows = []
for arg in sys.argv[2:]:
    label, enc, path = arg.split(':', 2)
    d = json.load(open(path))
    p = next(x for x in d['ref']['pairs']['pairs'] if x['spec'] == 'DeathKnight-Frost')
    ab = {a['ability']: a for a in p['abilities'] if a['kind'] == 'damage'}
    c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
    kill = c.execute("select (ended_ms-opened_ms)/1000.0, result from encounter where id=?", (int(enc),)).fetchone()
    deaths = c.execute("select sum(deaths), count(*) from encounter_player where encounter=?", (int(enc),)).fetchone()
    out = subprocess.run([sys.executable, '-I', os.path.join(here, 'idle.py'), db, enc, p['bot']], capture_output=True, text=True).stdout
    melee_wait = sum(float(l.split()[-2]) for l in out.splitlines() if 'no_rule_matched in_melee' in l)
    oor = sum(float(l.split()[-2]) for l in out.splitlines() if 'out_of_range' in l)
    r = p['dps'] / p['ref_dps']
    rows.append(r)
    def f(n):
        a = ab.get(n, {})
        return f"{a.get('casts') or 0}/{a.get('ref_casts') or 0} {((a.get('per_cast') or 0)/1000):.1f}/{((a.get('ref_per_cast') or 0)/1000):.1f}k {a.get('per_s',0)/1000:.1f}/{a.get('ref_per_s',0)/1000:.1f}k/s"
    print(f"{label:6s} enc {enc:>2s} {kill[1]} {kill[0]:6.1f} s players {deaths[1]} deaths {deaths[0]}  {p['bot']:11s} {p['dps']:5.1f}/{p['ref_dps']:.1f} k/s = {r:.2f}  "
          f"active {p['active_s']:.0f}/{p['ref_active_s']:.0f} s  idle in melee {melee_wait:.0f} s, out of range {oor:.0f} s")
    print(f"        Obliterate {f('Obliterate')} | Reaper's Mark {f(chr(82)+'eaper'+chr(39)+'s Mark')} | Exterminate {f('Exterminate')} | Howling Blast {f('Howling Blast')} | Melee {ab.get('Melee',{}).get('per_s',0)/1000:.1f}/{ab.get('Melee',{}).get('ref_per_s',0)/1000:.1f}k/s")
print(f"median {statistics.median(rows):.2f}  worst {min(rows):.2f}  copies {len(rows)}")
