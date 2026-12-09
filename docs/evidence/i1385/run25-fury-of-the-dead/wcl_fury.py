import sys, json, datetime, random
sys.path.insert(0, '/tmp/i1385ah/wcl'); import wcl
out = []
for eid in (3429, 3492):
    codes = []
    for page in (1, 2):
        d = wcl.q('query($e:Int!,$p:Int!){worldData{encounter(id:$e){characterRankings(difficulty:1,metric:dps,page:$p)}}}', {'e': eid, 'p': page})
        for r in d['data']['worldData']['encounter']['characterRankings']['rankings']:
            codes.append((r['report']['code'], r['report']['fightID'], r['startTime']))
    seen = {}
    for c in codes: seen.setdefault((c[0], c[1]), c[2])
    keys = sorted(seen); random.Random(1).shuffle(keys)
    for code, fid in keys[:12]:
        d = wcl.q('query($c:String!,$f:[Int]!){reportData{report(code:$c){startTime fights(fightIDs:$f){id startTime endTime} table(fightIDs:$f, dataType:Buffs, abilityID:1296934) playerDetails(fightIDs:$f)}} rateLimitData{pointsSpentThisHour limitPerHour pointsResetIn}}', {'c': code, 'f': [fid]})
        rep = d['data']['reportData']['report']
        f = rep['fights'][0]; dur = f['endTime'] - f['startTime']
        auras = rep['table']['data'].get('auras', [])
        pd = rep['playerDetails']['data']['playerDetails']
        nplayers = sum(len(pd.get(k, [])) for k in ('tanks', 'healers', 'dps'))
        upt = [a.get('totalUptime', 0) / dur for a in auras]
        when = datetime.datetime.utcfromtimestamp((rep['startTime'] + f['startTime']) / 1000)
        out.append(dict(encounter=eid, code=code, fight=fid, date=when.isoformat()[:16], players=nplayers, with_buff=len(auras), mean_uptime=round(sum(upt) / len(upt), 3) if upt else 0))
        print(json.dumps(out[-1]), flush=True)
json.dump(out, open('/tmp/i1385ah/wcl/fury.json', 'w'), indent=1)
