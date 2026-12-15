import json, sys, re, sqlite3, statistics
# usage: summary.py DB file.json [file.json...]
db = sqlite3.connect('file:%s?mode=ro' % sys.argv[1], uri=True)
ABIL = ['Lightning Bolt', 'Lava Burst', 'Earth Shock', 'Voltaic Blaze', 'Tempest', 'Chain Lightning', 'Elemental Blast']
for f in sys.argv[2:]:
    d = json.load(open(f))
    enc = d['encounter']
    r = d['ref']
    pl = r['players']
    ours_s, ref_s = pl['ours_s'], pl['ref_s']
    raid = pl['raid'][0]
    deaths = len(d.get('deaths') or [])
    print('%s: enc %s %s %.1f s (ref %.1f s); raid %.0f/%.0f k/s (%.2f); deaths %d' % (
        f.split('/')[-1], enc.get('id', enc) if isinstance(enc, dict) else enc, (enc.get('result') if isinstance(enc, dict) else ''),
        ours_s, ref_s, raid['ks'], raid['ref_ks'], raid['vs_ref'], deaths))
    for p in r['pairs']['pairs']:
        if p['spec'] != 'Shaman-Elemental':
            continue
        g = db.execute("select guid from bot where name=?", (p['bot'],)).fetchone()
        hard = []
        if g:
            enc_id = enc['id'] if isinstance(enc, dict) else enc
            row = db.execute("select opened_ms, closed_ms from encounter where id=?", (enc_id,)).fetchone() if False else None
            for t, sp, ms in db.execute("select t, json_extract(payload,'$.spell'), json_extract(payload,'$.cast_ms') from event where guid=? and feature='rotation' and type='cast' and json_extract(payload,'$.what')='face_hold' order by t", (g[0],)):
                if ms and ms > 0: hard.append((t, int(sp), ms))
        gaps = [(hard[i+1][0]-hard[i][0])/1000 for i in range(len(hard)-1) if hard[i+1][0]-hard[i][0] < 10000]
        print('  %s vs %s: %.1f/%.1f k/s (%.2f); hard casts %d, median gap between hard-cast starts %.2f s' % (
            p['bot'], p['label'], p['dps'], p['ref_dps'], p['dps']/p['ref_dps'], len(hard), statistics.median(gaps) if gaps else 0))
        for a in p['abilities']:
            if a['ability'] not in ABIL or a['kind'] != 'damage':
                continue
            cpm = a['casts']*60/ours_s; rcpm = (a['ref_casts'] or 0)*60/ref_s
            print('    %-16s casts/min %5.2f/%5.2f  per_cast %7s/%7s  k/s %5.1f/%5.1f (%.2f)' % (
                a['ability'], cpm, rcpm,
                '%.0f' % a['per_cast'] if a['per_cast'] else '-', '%.0f' % a['ref_per_cast'] if a['ref_per_cast'] else '-',
                a['per_s']/1000, (a['ref_per_s'] or 0)/1000, (a['per_s']/a['ref_per_s']) if a['ref_per_s'] else 0))
        for c in p['cooldowns']:
            if c['ability'] in ('Ascendance', 'Stormkeeper'):
                print('    cooldown %s %d/%d' % (c['ability'], c['n'], c['ref_n']))
