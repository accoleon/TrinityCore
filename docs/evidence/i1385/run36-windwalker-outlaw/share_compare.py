"""Per-spell damage share of a bot's dummy window beside the retail raid finder share (spec_mix.py output), both renormalised
over the abilities the bot's spell hits can record (retail Melee, trinkets and other item damage left out).
usage: python3 -I share_compare.py <bots-events.sqlite> <since epoch ms> <window s> <bot> <spec_mix output> <encounter> <class-spec>"""
import collections, json, re, sqlite3, sys

GROUPS = {
    'Monk-Windwalker': {
        'Fists of Fury': ({113656}, {113656, 117418}), 'Rising Sun Kick': ({107428}, {185099, 107428}),
        'Spinning Crane Kick': ({107270}, {107270}), 'Dual Threat': ({451839}, {451839}), 'Blackout Kick': ({100784}, {100784, 228649}),
        'Tiger Palm': ({100780}, {100780}), 'Rushing Wind Kick': ({468179}, {468179}), 'Whirling Dragon Punch': ({152175}, {158221, 451767, 152175}),
        'Zenith Stomp': ({1272696}, {1272696}), 'Touch of Death': ({322109}, {322109}), 'Flurry Strikes': ({450615}, {450615}),
    },
    'Rogue-Outlaw': {
        'Main Gauche': ({86392}, {86392}), 'Dispatch': ({2098}, {2098}), 'Between the Eyes': ({315341}, {315341}),
        'Pistol Shot': ({185763}, {185763}), 'Sinister Strike': ({193315}, {193315, 197834}), 'Killing Spree': ({51690}, {51690, 57841}),
        'Unseen Blade': ({441144}, {441144}), 'Coup de Grace': ({441776}, {441776}), 'Blade Rush': ({271881}, {271881}),
        'Ambush': ({8676}, {8676}), 'Poison': ({315585}, {315585, 8680}), 'Blade Flurry': ({13877}, {13877, 22482}),
    },
}
path, since, win, bot, mixfile, enc, spec = sys.argv[1], int(sys.argv[2]), float(sys.argv[3]), sys.argv[4], sys.argv[5], sys.argv[6], sys.argv[7]
text = open(mixfile).read()
block = text.split(f'=== {enc} {spec.replace("-", " ")}')[1].split('===')[0]
share = block.split('damage share % by spell')[1].split('damage share % by target')[0]
retail = {int(m.group(1)): float(m.group(2)) for m in re.finditer(r'^\s+(\d+) .*?\s([\d.]+)\s+\(in', share, re.M)}
db = sqlite3.connect(f'file:{path}?mode=ro', uri=True)
(g,) = db.execute('SELECT guid FROM bot WHERE name=?', (bot,)).fetchone()
hits = [json.loads(p) for t, p in db.execute("SELECT t, payload FROM event WHERE guid=? AND t>=? AND type='spellhit' ORDER BY t", (g, since))]
rows = db.execute("SELECT t FROM event WHERE guid=? AND t>=? AND type='spellhit' ORDER BY t", (g, since)).fetchall()
t0 = rows[0][0] if rows else since
hits = [p for (t,), p in zip(rows, hits) if t < t0 + win * 1000 and p.get('kind') != 'heal' and p.get('caster_guid') == g and p.get('victim') == "Raider's Training Dummy"]
bot_by = collections.Counter()
for p in hits: bot_by[p['spell']] += p['amount']
groups = GROUPS[spec]
r_tot = sum(sum(retail.get(i, 0) for i in r) for r, b in groups.values())
b_tot = sum(sum(bot_by.get(i, 0) for i in b) for r, b in groups.values())
other = sum(v for k, v in bot_by.items() if not any(k in b for r, b in groups.values()))
print(f'{bot} vs retail {spec} encounter {enc}: shares over the listed abilities (retail {r_tot:.1f}% of its total; bot hits outside the list {other})')
print(f'  {"ability":<24} {"retail%":>8} {"bot%":>8} {"diff":>7}')
for name, (r, b) in groups.items():
    rs = 100 * sum(retail.get(i, 0) for i in r) / r_tot if r_tot else 0
    bs = 100 * sum(bot_by.get(i, 0) for i in b) / b_tot if b_tot else 0
    print(f'  {name:<24} {rs:8.1f} {bs:8.1f} {bs - rs:+7.1f}')
