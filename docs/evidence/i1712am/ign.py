import json, sys, collections
d = json.load(open(sys.argv[1]))
for k in d['kills']:
    ev = [e for e in k['events']]
    srcs = collections.Counter(e['source'] for e in ev if e['ability']==1262887)
    for src in srcs:
        es = [e for e in ev if e['source']==src]
        ign = [e for e in es if e['ability']==1262887 and e['type'] in ('applydebuff','refreshdebuff')]
        dmg = [e for e in es if e['type']=='damage' and e['ability']!=1262887]
        followed = collections.Counter(); total = collections.Counter()
        for e in dmg:
            if e.get('tick'): continue
            total[e['ability_name']] += 1
            if any(i['target']==e['target'] and 0 <= i['t_s']-e['t_s'] <= 0.12 for i in ign):
                followed[e['ability_name']] += 1
        print(k['report'], src, 'ignite apply/refresh', len(ign))
        for a in total: print('   %-16s damage %4d followed by Ignite %4d' % (a, total[a], followed[a]))
        ticks = [e for e in es if e['ability']==1262887 and e['type']=='damage']
        print('   ignite ticks', len(ticks), 'sum', sum(e.get('amount',0) for e in ticks))
