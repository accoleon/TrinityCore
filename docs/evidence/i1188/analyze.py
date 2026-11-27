"""Item 1188 read of a slice run: analyze.py <Server.log> <bots-events.sqlite> <run_id> <from_t_ms> [aura_samples|-].
Per Mistweaver healer (Mmhe*), from the `MonkMistweaver:` lines of the Server.log given (the window's log, cut at its boundaries) and the
bots-events rows at or after from_t_ms:
(1) Invoke Chi-Ji 325197: invokes, 343818 applied and its duration; 343818 procs per kick spell, gusts per proc (3) and allies per proc (<= 2);
    343819 heal lines;
(2) Celestial Harmony 343655: Chi Cocoon 406139 targets per invoke (5 wanted) and the absorb percent (24); 202090 stacks set on invoke (4);
(3) Lifecycles 197915: buffs applied by each spell (20% rolls), buffs consumed and the Mana Tea 115867 stacks granted per consumption (1);
(4) Rapid Diffusion 388847: Renewing Mist 119611 applications per spell and the aura duration read back (6000 ms);
(5) Pool of Mists 173841: the charge recovery before -> after of the other spell (1000 ms less when a charge recovers), 115151 max charges (3);
(6) Mistline 1280297: the multiplier applied (x before -> x after = x before * 6) and the carrier picked (lowest health);
(7) Mist Caller 1266811: 191894 on the caster per Vivify;
(8) Morning Breeze 1277302: Thunder Focus Tea resets (charges before -> after), Rising Sun Kick 185099 Mastery bonus;
    Thunder Focus Tea's own Rising Sun Kick reduction (charge recovery before -> after, -9000 ms);
(9) Secret Infusion 388491: the stat buff per consumer (124682 -> 388498, 115151 -> 388497, 107428 -> 388500) and its percent (4);
(10) Emperor's Elixir 1268807: Soothing Mist after an empowered Enveloping Mist, Jadefire Stomp 1248812 after an empowered Rising Sun Kick,
    1248815 hits and the Ancient Teachings lines for 1248815 (20%);
(11) Yu'lon's Grace 414131: 414143 amount steps (1% of maximum health) and the largest share (<= 10%);
(12) Dance of Chi-Ji 438439: 438443 consumed per Spinning Crane Kick, pulses at +400%;
(13) Dome of Mist 202577: 205655 lines;
(14) bots-events: rotation casts of 325197 / 388615 (cast_verified), Group wipes, deaths;
(15) aura samples (`.bots aura <healer> <id>`): the largest 202090 stack, 414143 amount, 115867 stack, 343818 presence per healer."""
import collections, json, re, sqlite3, sys

LOG, DB, RUN, FROM = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
SAMPLES = sys.argv[5] if len(sys.argv) > 5 and sys.argv[5] != '-' else None
lines = [l.split('MonkMistweaver: ', 1)[1].rstrip('\n') for l in open(LOG, errors='replace') if 'MonkMistweaver: ' in l]
C = collections.Counter
H = r'(Mmhe\w+)'


def each(rx):
    r = re.compile(rx)
    return [m for m in (r.match(l) for l in lines) if m]


def show(title, counter):
    print(f'  {title}: ' + (', '.join(f'{k}={v}' for k, v in sorted(counter.items())) if counter else 'none'))


print('(1) Invoke Chi-Ji 325197')
inv = each(rf'Invoke Chi-Ji 325197 of {H}: 343818 (\w+) for (\d+) ms')
show('invokes per healer', C(m[1] for m in inv)); show('343818 applied / ms', C(f'{m[2]} {m[3]}' for m in inv))
gp = each(rf'Invoke Chi-Ji 343818 of {H} after (\d+): Gust of Mists 343819 x(\d+) on (\d+) nearest of (\d+) wanted')
show('gust procs per kick spell', C(m[2] for m in gp)); show('gusts per proc', C(m[3] for m in gp)); show('allies per proc / wanted', C(f'{m[4]}/{m[5]}' for m in gp))
gh = each(rf'Gust of Mists 343819 of {H} heals (\w+) for (\d+)')
print(f'  343819 heal lines: {len(gh)}, amounts min/median/max: ' + (lambda a: f'{a[0]}/{a[len(a) // 2]}/{a[-1]}' if a else '-')(sorted(int(m[3]) for m in gh)))

print('(2) Celestial Harmony 343655')
co = each(rf'Celestial Harmony 343655 of {H}: Chi Cocoon 406139 absorb (\d+) \((\d+)% of (\d+) maximum health(?:; base \d+%)?\) on (\d+) of (\d+) wanted')
show('cocoons applied / wanted', C(f'{m[5]}/{m[6]}' for m in co)); show('absorb percent', C(m[3] for m in co))
print('  absorb == pct x max health: ' + str(all(int(m[2]) == int(m[4]) * int(m[3]) // 100 for m in co) if co else '-'))
st = each(rf'Celestial Harmony 343655 of {H}: Teachings of the Monastery 202090 now (\d+) stacks')
show('202090 stacks after invoke', C(m[2] for m in st))

print('(3) Lifecycles 197915')
show('buff applied by spell', C(f'{m[2]}->{m[4]}' for m in each(rf'Lifecycles 197915 of {H}: (\d+) \((\d+)% roll\) applied (\d+)')))
lc = each(rf'Lifecycles 197915 of {H}: (\d+) consumed by (\d+) -> Mana Tea 115867 \+(\d+) now (\d+) stacks')
show('buff consumed by spell', C(f'{m[2]} by {m[3]}' for m in lc)); show('Mana Tea stacks granted', C(m[4] for m in lc))

print('(4) Rapid Diffusion 388847')
rd = each(rf'Rapid Diffusion 388847 of {H} after (\d+): Renewing Mist 119611 on (\w+) \((\d+)% health\) for (\d+) ms \(aura (\d+) ms\)')
show('applications per spell', C(m[2] for m in rd)); show('duration set / aura read back', C(f'{m[5]}/{m[6]}' for m in rd))

print('(5) Pool of Mists 173841')
pm = each(rf'Pool of Mists 173841 of {H}: (\d+) reduces (\d+) \(charge category (\d+)\) by (\d+) ms: (\d+)/(\d+) charges, (\d+) ms to the next -> (\d+)/(\d+) charges, (\d+) ms to the next; \d+ charge category \d+ (\d+)/(\d+) charges')
recovering = [m for m in pm if int(m[8]) > 0]
show('casts per spell', C(m[2] for m in pm)); show('with a charge recovering (before - after ms)', C(f'{m[2]}: {int(m[8]) - int(m[11])}' for m in recovering))
show('own max charges after the cast (115151 -> 3 with the third charge)', C(f'{m[2]}: {m[13]}' for m in pm))

print('(6) Mistline 1280297')
ml = each(rf'Mistline 1280297 of {H}: 119611 on (\w+) \((\d+)% health, lowest of (\d+) carriers\) \+(\d+)%: heal -?\d+ x([\d.]+) -> x([\d.]+)')
show('bonus percent', C(m[5] for m in ml)); print(f'  lines {len(ml)}; after == before x 6 (+500%, 4 decimals): {sum(abs(float(m[7]) - float(m[6]) * 6) < 0.001 for m in ml)}')
show('carriers on the line', C(m[4] for m in ml))

print('(7) Mist Caller 1266811')
show('191894 on self per healer', C(m[1] for m in each(rf'Mist Caller 1266811 of {H}: Gust of Mists 191894 on self after 116670')))

print('(8) Morning Breeze 1277302 / Thunder Focus Tea')
mb = each(rf'Morning Breeze 1277302 of {H}: Thunder Focus Tea resets Rising Sun Kick \(charge category 1518\): (\d+)/1 charges, (\d+) ms to the next -> (\d+)/1 charges, (\d+) ms to the next')
show('resets (before -> after)', C(f'{m[2]}/1 {"recovering" if int(m[3]) else "ready"} -> {m[4]}/1 {m[5]} ms' for m in mb))
md = each(rf'Morning Breeze 1277302 of {H}: Rising Sun Kick 185099 on .* \+([\d.]+)% \(Mastery\)')
show('185099 Mastery bonus percent', C(m[2] for m in md))
tf = each(rf'Thunder Focus Tea 116680 of {H} Rising Sun Kick charge category 1518 recovery (\d+) ms -> (\d+) ms \((-?\d+) ms\)')
show('TFT Rising Sun Kick recovery before - after (ms)', C(int(m[2]) - int(m[3]) for m in tf))
show('TFT consumed by', C(m[2] for m in each(rf'Thunder Focus Tea 116680 of {H} consumed by (\d+)')))

print('(9) Secret Infusion 388491')
show('consumer -> stat +%', C(f'{m[2]}->{m[3]} +{m[4]}' for m in each(rf'Secret Infusion 388491 of {H}: Thunder Focus Tea consumed by (\d+) -> (\d+) \+(\d+)%')))

print('(10) Emperor\'s Elixir 1268807')
show('Soothing Mist (result, channel aura)', C(f'{m[3]} {m[4]}' for m in each(rf"Emperor's Elixir 1268807 of {H}: empowered Enveloping Mist -> Soothing Mist 115175 on (\w+): result (\d+), channel aura (\w+)")))
show('Soothing Mist 500 ms later (aura, channeling)', C(f'{m[2]} {m[3]}' for m in each(rf"Emperor's Elixir 1268807 of {H}: Soothing Mist 115175 500 ms later: aura on \w+ (\w+) \(-?\d+ ms left\), channeling (\d+)")))
show('Jadefire Stomp 1248812 (result)', C(m[2] for m in each(rf"Emperor's Elixir 1268807 of {H}: empowered Rising Sun Kick -> Jadefire Stomp 1248812 toward .*: result (\d+)")))
print(f'  1248815 hits: {len(each(rf"Jadefire Stomp 1248815 of {H} hits"))}')
show('Ancient Teachings share for 1248815', C(m[2] for m in each(rf'Ancient Teachings 388023 of {H}: \d+ damage by 1248815 -> 388024 heal \d+ \((\d+)%\)')))

print('(11) Yu\'lon\'s Grace 414131')
yg = each(r"Yu'lon's Grace 414131 of (\w+): 414143 absorb (\d+) -> (\d+) \(([\d.]+)% of (\d+) maximum health, most (\d+) = (\d+)%\)")
steps = C(); top = {}
for m in yg:
    mh = int(m[5]); step = int(m[3]) - int(m[2])
    if step > 0:
        steps[round(100.0 * step / mh, 1)] += 1
    top[m[1]] = max(top.get(m[1], 0.0), float(m[4]))
show('step in % of maximum health', steps); show('largest share per monk (%)', C({k: v for k, v in top.items()}))

print('(12) Dance of Chi-Ji 438439')
show('438443 consumed per healer', C(m[1] for m in each(rf'Dance of Chi-Ji 438443 of {H} consumed by Spinning Crane Kick 101546: \+(\d+)% damage')))
show('pulses at bonus', C(m[2] for m in each(rf'Dance of Chi-Ji 438439 of {H}: Spinning Crane Kick 107270 pulse \d+ at \+(\d+)%')))

print('(13) Dome of Mist 202577')
print(f'  205655 lines: {len(each(r"Dome of Mist 202577"))}')

print('(14) bots-events')
db = sqlite3.connect(f'file:{DB}?mode=ro', uri=True)
q = lambda sql, *a: db.execute(sql, a).fetchall()
for spell in (325197, 388615, 116680, 124682, 116670):
    n = q("SELECT b.name, COUNT(*) FROM event e JOIN bot b USING(guid) WHERE e.run_id=? AND e.t>=? AND e.subsystem='Combat' AND e.feature='rotation' "
          "AND e.type='cast_verified' AND json_extract(e.payload,'$.spell')=? GROUP BY 1", RUN, FROM, spell)
    print(f'  cast_verified {spell}: ' + (', '.join(f'{a}={b}' for a, b in n) or 'none'))
WIPES = "SELECT COUNT(*) FROM event WHERE run_id=? AND t>=? AND subsystem='Group' AND feature='wipe'"
DEATHS = "SELECT COUNT(*) FROM event WHERE run_id=? AND t>=? AND feature='death'"
print(f'  Group wipe rows: {q(WIPES, RUN, FROM)[0][0]}')
print(f'  death rows: {q(DEATHS, RUN, FROM)[0][0]}')

if SAMPLES:
    print('(15) aura samples')
    best = collections.defaultdict(dict)
    for l in open(SAMPLES):
        p = l.split()
        if len(p) < 3:
            continue
        h, s = p[1], p[2]
        m = re.search(r'present stacks (\d+).*?effects 0=(-?\d+)', l)
        if m:
            cur = best[h].get(s, (0, 0))
            best[h][s] = (max(cur[0], int(m[1])), max(cur[1], int(m[2])))
    for h in sorted(best):
        print(f'  {h}: ' + ', '.join(f'{s} max stacks {v[0]} max e0 {v[1]}' for s, v in sorted(best[h].items())))
