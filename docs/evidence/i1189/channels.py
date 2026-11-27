import re, sys, collections
# Per Celestial Conduit channel: bot, ticks (heal lines), end mode, how Unity Within resolved; claws per Tiger Palm cast is not in Server.log.
open_ch = {}; rows = []
for line in open(sys.argv[1], errors='replace'):
    m = re.search(r"Celestial Conduit 443028 of (\w+): channel (\d+) ms", line)
    if m: open_ch[m[1]] = {'bot': m[1], 'ms': m[2], 'ticks': 0, 'mode': '?', 'unity': '-'}; continue
    m = re.search(r"Celestial Conduit 443028 of (\w+) tick: heal", line)
    if m and m[1] in open_ch: open_ch[m[1]]['ticks'] += 1; continue
    m = re.search(r"Unity Within 443589 of (\w+): 443591 calls the August Celestials at 200% \((\w[\w-]*)\)", line)
    if m and m[1] in open_ch: open_ch[m[1]]['unity'] = m[2]; continue
    m = re.search(r"Jade Sanctuary 443059 of (\w+): Celestial Conduit ended \(mode (\d+)\)", line)
    if m and m[1] in open_ch: open_ch[m[1]]['mode'] = m[2]; continue
    m = re.search(r"Unity Within 443589 of (\w+): (auto-cast 443591|Celestial Conduit ended \(mode \d+\) with 443591 already used)", line)
    if m and m[1] in open_ch:
        c = open_ch.pop(m[1]); c['end'] = 'auto-cast' if m[2].startswith('auto') else 'used'; rows.append(c)
print("bot | channel ms | heal ticks | end mode | 443591")
for c in rows + list(open_ch.values()):
    print(f"{c['bot']} | {c['ms']} | {c['ticks']} | {c['mode']} | {c.get('end', 'open')} ({c['unity']})")
