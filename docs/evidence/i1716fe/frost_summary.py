import sqlite3, sys, json, statistics as st, re
db = sys.argv[1]; encs = [int(x) for x in sys.argv[2].split(',')]; labels = sys.argv[3].split(',')
reffiles = sys.argv[4].split(',')
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
ref = {325461: (4500, 25651), 1264084: (10621, 33431), 441424: (42067, 78799), 441426: (16812, 33625)}
print("Flodimc (DeathKnight-Frost) per pull against Qd8PDF6ZC7MtLWXG#22 DeathKnight-Frost#195 (192.0 s)")
print("retail: Obliterate crit 39/43 (0.91) and 38/43 (0.88); Killing Machine 59 gains (36 applybuff, 16 applybuffstack, 7 refreshbuff) = 18.4/min; Empower Rune Weapon 12 casts = 3.75/min; Frost 52.5 k/s")
hdr = "pull label                  dur_s  obl_crit_325461 obl_crit_1264084 KM_gain/min(ratio) ERW/min  " + "  ".join(f"{s}_nc  {s}_cr" for s in ref) + "  dps_k  ratio"
print(hdr)
for enc, lab, rf in zip(encs, labels, reffiles):
    o, e = c.execute("select opened_ms, ended_ms from encounter where id=?", (enc,)).fetchone(); dur = (e - o) / 1000
    hits = {}
    for (p,) in c.execute("select payload from event where type='spellhit' and t between ? and ? and json_extract(payload,'$.caster')='Flodimc'", (o, e)):
        d = json.loads(p)
        if d['kind'] == 'dmg': hits.setdefault(d['spell'], []).append(d)
    def cr(sp):
        v = hits.get(sp, []); return sum(1 for d in v if d['crit']) / max(1, len(v))
    km = c.execute("select sum(applications)+sum(refreshes) from encounter_aura where encounter=? and guid=98 and spell=51124", (enc,)).fetchone()[0] or 0
    erw = c.execute("select hits from encounter_spell where encounter=? and guid=98 and spell=47568 and kind='cast'", (enc,)).fetchone()
    erw = erw[0] if erw else 0
    cols = []
    for sp, (rn, rc) in ref.items():
        v = hits.get(sp, [])
        nc = [d['amount'] + d['absorbed'] for d in v if not d['crit']]; cc = [d['amount'] + d['absorbed'] for d in v if d['crit']]
        cols.append(f"{(st.mean(nc)/rn if nc else 0):.2f}  {(st.mean(cc)/rc if cc else 0):.2f}")
    m = re.search(r"^DeathKnight-Frost\s+1\s+([\d.]+)\s+1\s+52\.5\s+([\d.]+)", open(rf).read(), re.M)
    kmpm = km / dur * 60
    print(f"{enc:4d} {lab:22s} {dur:6.1f}  {cr(325461):.2f}             {cr(1264084):.2f}             {kmpm:5.1f} ({kmpm/18.4:.2f})       {erw/dur*60:4.2f}    " + "    ".join(cols) + f"    {m.group(1) if m else '?'}   {m.group(2) if m else '?'}")
