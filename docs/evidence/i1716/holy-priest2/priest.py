#!/usr/bin/env python3
"""Holy Priest per copy against its reference player (Priest-Holy 1 of YrXcwT3CxzbGtPQg#1): raw and effective healing per
second, per-ability raw (amount + overheal + absorbs) and effective healing per second, casts per minute, Echo of Light's
share of healing, end-of-pull mana.
usage: priest.py SQLITE LAB=ENC[,LAB=ENC...]   (run from the repository root)
Ours: encounter_spell rows of the priest (heal, absorb), Combat.rotation.cast_verified and cast_unverified events for casts, Encounter.pull.power.
Reference: the Warcraft Logs Healing table of the reference fight filtered to the reference player (per-ability total and
overheal), and the reference JSON's cast counts."""
import json, pathlib, sqlite3, sys
root = pathlib.Path('/home/accoleon/wowmidnight')
sys.path.insert(0, str(root / 'tools' / 'lib'))
import wcl as wcllib
REFJSON = root / 'docs/reference/wcl/3470-raid-finder-nekzali.json'
ref = json.load(open(REFJSON))
player = [p for p in ref['players'] if p['name'] == 'Priest-Holy 1'][0]
c = wcllib.Wcl(pathlib.Path.home() / 'wowmidnight-runtime/cache/warcraftlogs')
r = c.query('{ reportData { report(code: "%s") { table(dataType: Healing, fightIDs: [%d], sourceID: %d) } } }' % (ref['report'], ref['fight'], player['actor_id']))
t = (r.get('data') or r)['reportData']['report']['table']['data']
rdur = t['totalTime'] / 1000
refab = {}
for e in t['entries']:
    refab[e['guid']] = dict(name=e['name'], eff=e['total'], raw=e['total'] + e.get('overheal', 0), hits=e.get('hitCount', 0))
# Reference heal events of the player (Warcraft Logs events, dataType Healing, sourceID): count and raw (amount + overheal + absorbed).
def _refevents():
    out, st = [], None
    fr = c.query('{ reportData { report(code: "%s") { fights(fightIDs:[%d]) { startTime endTime } } } }' % (ref['report'], ref['fight']))
    f = (fr.get('data') or fr)['reportData']['report']['fights'][0]; st = f['startTime']
    while st is not None:
        q = c.query('{ reportData { report(code: "%s") { events(dataType: Healing, fightIDs:[%d], sourceID: %d, startTime: %d, endTime: %d, limit: 10000) { data nextPageTimestamp } } } }' % (ref['report'], ref['fight'], player['actor_id'], st, f['endTime']))
        e = (q.get('data') or q)['reportData']['report']['events']; out += e['data']; st = e['nextPageTimestamp']
    return [e for e in out if e.get('type') == 'heal']
_rev = _refevents()
def _refsum(sid):
    l = [e for e in _rev if e['abilityGameID'] == sid]
    return len(l), sum(e.get('amount', 0) + e.get('overheal', 0) + e.get('absorbed', 0) for e in l)
REF_POM_N, REF_POM_RAW = _refsum(33110); REF_PP_N, REF_PP_RAW = _refsum(1246798); REF_RENEW_N, REF_RENEW_RAW = _refsum(139)
ref_raw = sum(v['raw'] for v in refab.values()); ref_eff = sum(v['eff'] for v in refab.values())
refcasts = {int(k): v['n'] for k, v in player['cast_counts'].items()}
db = sqlite3.connect('file:%s?mode=ro' % sys.argv[1], uri=True)
names = {}
def nm(s):
    if s in names: return names[s]
    n = refab.get(s, {}).get('name') or player['cast_counts'].get(str(s), {}).get('name')
    names[s] = n or str(s); return names[s]
known = {139:'Renew',1246798:'Prompt Prognosis',2050:'Holy Word: Serenity',33110:'Prayer of Mending',77489:'Echo of Light',443126:'Piety',1262763:'Benediction',
         243241:'Cosmic Ripple',1250581:'Ultimate Serenity',1215266:'Dispersing Light',368276:'Binding Heal',2061:'Flash Heal',
         64844:'Divine Hymn',33076:'Prayer of Mending',585:'Smite',14914:'Holy Fire',88625:'Holy Word: Chastise',596:'Prayer of Healing',
         1307578:'Soulcoil Barrier',167152:'Refreshing Food',1231418:'Healthstone',47788:'Guardian Spirit',64843:'Divine Hymn',527:'Purify'}
names.update(known)
print(f'Reference Priest-Holy 1: raw {ref_raw/rdur/1000:.1f} k/s, effective {ref_eff/rdur/1000:.1f} k/s over {rdur:.1f} s; Echo of Light {100*refab.get(77489,{}).get("eff",0)/ref_eff:.1f}% of effective, {100*refab.get(77489,{}).get("raw",0)/ref_raw:.1f}% of raw')
for item in sys.argv[2].split(','):
    lab, enc = item.split('='); enc = int(enc)
    e = db.execute('select opened_ms, ended_ms, result from encounter where id=?', (enc,)).fetchone()
    dur = (e[1] - e[0]) / 1000
    g = db.execute("select guid, name, active_ms from encounter_player where encounter=? and name like 'Flolarsiar%'", (enc,)).fetchone()
    ab = {}
    for spell, kind, amt, ov, hits in db.execute("select spell, kind, sum(amount), sum(overheal), sum(hits) from encounter_spell where encounter=? and guid=? and kind in ('heal','absorb') group by spell, kind", (enc, g[0])):
        a = ab.setdefault(spell, dict(eff=0, raw=0, hits=0)); a['eff'] += amt; a['raw'] += amt + ov; a['hits'] += hits
    raw = sum(v['raw'] for v in ab.values()); eff = sum(v['eff'] for v in ab.values())
    casts = {}
    for (p,) in db.execute("select payload from event where guid=? and feature='rotation' and type in ('cast_verified','cast_unverified') and t between ? and ?", (g[0], e[0], e[1])):
        s = json.loads(p).get('spell'); casts[s] = casts.get(s, 0) + 1
    mana = db.execute("select payload from event where feature='pull' and type='power' and guid=? and json_extract(payload,'$.encounter')=? and json_extract(payload,'$.at')='end'", (g[0], enc)).fetchone()
    mp = json.loads(mana[0]) if mana else {}
    print(f'\n== {lab} encounter {enc} ({e[2]}, {dur:.1f} s) {g[1]}: raw {raw/dur/1000:.1f} / {ref_raw/rdur/1000:.1f} k/s = {raw/dur/(ref_raw/rdur):.2f}; effective {eff/dur/1000:.1f} / {ref_eff/rdur/1000:.1f} k/s = {eff/dur/(ref_eff/rdur):.2f}; active {g[2]/1000:.1f} s; mana at end {100.0*mp["mana"]/mp["mana_max"] if mp.get("mana_max") else float("nan"):.1f}%')
    print(f'   Echo of Light share: effective {100*ab.get(77489,{}).get("eff",0)/max(eff,1):.1f}% (ref {100*refab.get(77489,{}).get("eff",0)/ref_eff:.1f}%), raw {100*ab.get(77489,{}).get("raw",0)/max(raw,1):.1f}% (ref {100*refab.get(77489,{}).get("raw",0)/ref_raw:.1f}%)')
    print(f'   {"ability":24}{"id":>8}{"raw k/s":>9}{"ref raw":>9}{"eff k/s":>9}{"ref eff":>9}{"hits":>6}{"ref hits":>9}')
    for s in sorted(set(ab) | set(refab), key=lambda s: -(ab.get(s, {}).get('raw', 0) + refab.get(s, {}).get('raw', 0))):
        a = ab.get(s, dict(eff=0, raw=0, hits=0)); b = refab.get(s, dict(eff=0, raw=0, hits=0))
        print(f'   {nm(s)[:24]:24}{s:>8}{a["raw"]/dur/1000:9.2f}{b["raw"]/rdur/1000:9.2f}{a["eff"]/dur/1000:9.2f}{b["eff"]/rdur/1000:9.2f}{a["hits"]:6}{b["hits"]:9}')
    pom = ab.get(33110, dict(eff=0, raw=0, hits=0)); pp = ab.get(1246798, dict(eff=0, raw=0, hits=0)); rn = ab.get(139, dict(eff=0, raw=0, hits=0))
    print(f'   Prayer of Mending as Warcraft Logs groups it (33110 + Prompt Prognosis 1246798): raw {(pom["raw"]+pp["raw"])/dur/1000:.2f} / {refab.get(33110,{}).get("raw",0)/rdur/1000:.2f} k/s; '
          f'33110 raw per heal {pom["raw"]/max(pom["hits"],1)/1000:.1f} k over {pom["hits"]} heals (reference events: {REF_POM_RAW/REF_POM_N/1000:.1f} k over {REF_POM_N}); '
          f'1246798 raw per heal {pp["raw"]/max(pp["hits"],1)/1000:.1f} k over {pp["hits"]} (reference {REF_PP_RAW/REF_PP_N/1000:.1f} k over {REF_PP_N})')
    print(f'   Renew: {rn["hits"]} ticks = {rn["hits"]/dur:.2f}/s (reference {REF_RENEW_N} = {REF_RENEW_N/rdur:.2f}/s), raw per tick {rn["raw"]/max(rn["hits"],1)/1000:.1f} k (reference {REF_RENEW_RAW/REF_RENEW_N/1000:.1f} k)')
    print(f'   casts per minute (ours / reference):')
    for s in sorted(set(casts) | set(refcasts), key=lambda s: -(casts.get(s, 0) + refcasts.get(s, 0))):
        print(f'     {nm(s)[:26]:26}{s:>8}  {casts.get(s,0)*60/dur:5.1f} / {refcasts.get(s,0)*60/ref["duration_s"]:5.1f}   ({casts.get(s,0)} / {refcasts.get(s,0)} casts)')
