"""Every player cast at a Restless Amani and every debuff applied to one, over the eleven Nek'zali raid finder kills of
the playbook (nekzali-playbook/scripts/wcl_playbook.py KILLS), by spell and role.
usage: WCL_RAW=<cache dir> [WCL_RO=<older cache>] python3 -I wcl_amani_cc.py <playbook scripts dir>"""
import sys, os, collections, json
sys.path.insert(0, sys.argv[1])
from wcl import q
import wcl_playbook as P

def main():
    casts_all = collections.Counter(); deb = collections.Counter(); kills_with = collections.defaultdict(set)
    for code, fid in P.KILLS:
        rep = q(P.FQ, {'c': code})['data']['reportData']['report']
        f = next(x for x in rep['fights'] if x['id'] == fid)
        s0, e0 = f['startTime'], f['endTime']
        names = {a['gameID']: a['name'] for a in rep['masterData']['abilities']}
        amani = {a['id'] for a in rep['masterData']['actors'] if a['name'] == 'Restless Amani'}
        pd = q(P.PQ, {'c': code, 'f': [fid]})['data']['reportData']['report']['playerDetails']['data']['playerDetails']
        role = {}
        for r, lst in pd.items():
            for p in lst:
                spec = (p.get('specs') or [{}])[0].get('spec', '') if p.get('specs') else p.get('spec', '')
                role[p['id']] = f"{p.get('type','')}-{spec}"
        for e in P.events(code, fid, s0, e0, 'Casts', 'Friendlies'):
            if e['type'] == 'cast' and e.get('targetID') in amani:
                k = (names.get(e['abilityGameID'], str(e['abilityGameID'])), e['abilityGameID'], role.get(e.get('sourceID'), 'pet/other'))
                casts_all[k] += 1; kills_with[k].add(code)
        for e in P.events(code, fid, s0, e0, 'Debuffs', 'Enemies'):
            if e['type'] in ('applydebuff', 'refreshdebuff') and e.get('targetID') in amani:
                k = (names.get(e['abilityGameID'], str(e['abilityGameID'])), e['abilityGameID'], role.get(e.get('sourceID'), 'pet/other'))
                deb[k] += 1
        print(code, 'done', file=sys.stderr, flush=True)
    print('# casts at Restless Amani, all spells (count, kills, spell, id, source spec)')
    for (n, i, r), c in casts_all.most_common():
        print(c, len(kills_with[(n, i, r)]), n, i, r, sep='\t')
    print('\n# debuffs applied or refreshed on Restless Amani (count, spell, id, source spec)')
    for (n, i, r), c in deb.most_common():
        print(c, n, i, r, sep='\t')

main()
