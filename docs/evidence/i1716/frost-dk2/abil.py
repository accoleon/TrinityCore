#!/usr/bin/env python3
"""Frost Death Knight per-ability rows (ours beside the reference player) from telemetry --ref --players --json files."""
import json, sys
for path in sys.argv[1:]:
    d = json.load(open(path))
    for p in d['ref']['pairs']['pairs']:
        if p['spec'] != 'DeathKnight-Frost':
            continue
        print(f"{path}: {p['bot']} dps {p['dps']:.1f} / ref {p['ref_dps']:.1f} = {p['dps']/p['ref_dps']:.2f}  active {p['active_s']:.1f} / {p['ref_active_s']:.1f} s")
        print(f"  {'ability':24s} {'casts':>5s} {'ref':>4s} {'per_cast':>9s} {'ref':>9s} {'per_s':>8s} {'ref':>8s} {'lost':>6s}")
        for a in p['abilities']:
            if a['kind'] != 'damage':
                continue
            pc = a['per_cast'] or 0; rpc = a['ref_per_cast'] or 0
            print(f"  {a['ability']:24s} {a['casts'] or 0:5d} {a['ref_casts'] or 0:4d} {pc:9.0f} {rpc:9.0f} {a['per_s']:8.0f} {a['ref_per_s']:8.0f} {(a['ref_per_s']-a['per_s'])/1000:6.2f}")
