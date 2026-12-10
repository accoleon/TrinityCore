import re, sys
src, suf, out = sys.argv[1], sys.argv[2], sys.argv[3]
s = open(src).read()
names = re.findall(r'^bot (\w+) ', s, re.M)
m = {n: n[:10] + suf for n in names}
s = re.sub(r'^bot (\w+) ', lambda x: 'bot ' + m[x.group(1)] + ' ', s, flags=re.M)
s = re.sub(r'^raid .*\n?', '', s, flags=re.M)
# The raid finder's MinGear (LFGDungeons 3316: 273) refuses the queue of the reference players staged below it: their
# own gear is replaced by the provisioned raid set of their role, the rest of the roster keeps the reference gear.
GATED = {'Lelkrael': 'dps raid', 'Thaethars': 'dps raid'}
# The provisioned raid set of Retribution and Beast Mastery stays empty: those two take the gear of the reference player
# of their spec nearest the MinGear above it.
DONOR = {'Muvlell': 'Beltranus', 'Flodrar': 'Fuseln', 'Hizeis': 'Beltranus', 'Kraenell': 'Baehelk'}
blocks = re.split(r'(?m)^(?=bot )', s)
for i, b in enumerate(blocks):
    m2 = re.match(r'bot (\w+) ', b)
    base = next((g for g in GATED if m2 and m2.group(1) == g[:10] + suf), None)
    if base:
        b = re.sub(r'(?ms)^  gear\n(    .*?\n)+', f'  gear provision {GATED[base]}  # intended: below the raid finder MinGear 273 in the reference gear\n', b)
        blocks[i] = b
    dbase = next((g for g in DONOR if m2 and m2.group(1) == g[:10] + suf), None)
    if dbase:
        donor = next(x for x in blocks if x.startswith('bot ' + DONOR[dbase][:10] + suf + ' '))
        gear = re.search(r'(?ms)^  gear\n(    .*?\n)+', donor).group(0)
        gear = gear.replace('  gear\n', f'  gear  # intended: {DONOR[dbase]}\'s reference gear, own gear below the raid finder MinGear 273\n', 1)
        blocks[i] = re.sub(r'(?ms)^  gear\n(    .*?\n)+', lambda _: gear, b)
s = ''.join(blocks)
head = f"# Reference raid of Qd8PDF6ZC7MtLWXG fight 22 under the suffix {suf}; the raid finder forms the raid (Bot.Raid.Enabled, Bot.Raid.DungeonId 3316).\n\ndefaults\n  level 90\n  goal raiding  # intended: the raid finder forms the raid (Bot.Raid.Enabled, Bot.Raid.DungeonId 3316), no party block\n\n"
open(out, 'w').write(head + s)
rel = f"# Releases the {suf} roster (goal none); staged after a restart, before the next roster.\n\ndefaults\n  goal none\n\n" + ''.join(f"bot {v}\n" for v in m.values())
open(out.replace('ref-', 'release-ref-'), 'w').write(rel)
