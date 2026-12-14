import gzip,json,glob,sys
code=sys.argv[1]; out={}
for p in glob.glob('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs/*.json.gz'):
    d=json.loads(gzip.decompress(open(p,'rb').read())); q=d.get('query','')
    if 'dataType: CombatantInfo' in q and code in q:
        for e in d['data']['reportData']['report']['events']['data']:
            out[str(e['sourceID'])]=dict(auras=[dict(id=a['ability'],name=a.get('name')) for a in e['auras']], stats={k:e[k] for k in ('intellect','agility','strength','critSpell','hasteSpell','mastery','versatilityDamageDone')})
json.dump(out,sys.stdout)
