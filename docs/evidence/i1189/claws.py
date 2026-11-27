import re, sys, sqlite3
# Xuen assists attributed to a Tiger Palm 100780 (Strength of the Black Ox 443110's "after Xuen's assist (<source>)" line, which every
# assist that found an enemy writes, plus the "no enemy" lines), and two Tiger Palm assists of one bot within 3 log lines (one cast).
log, db, since = sys.argv[1], sys.argv[2], int(sys.argv[3])
assists = []
for i, line in enumerate(open(log, errors='replace')):
    m = re.search(r"Strength of the Black Ox 443110 of (\w+) after Xuen's assist \((.*?) (\d+)\): 443112", line) or \
        re.search(r"Courage of the White Tiger 443087 of (\w+) by (.*?) (\d+): no enemy", line)
    if m and m[3] == '100780':
        assists.append((i, m[1], m[2]))
pairs = sum(1 for a, b in zip(assists, assists[1:]) if a[1] == b[1] and b[0] - a[0] <= 3)
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
tp = con.execute("SELECT count(*) FROM event e WHERE t > ? AND feature='rotation' AND type IN ('cast_verified','cast_unverified') AND json_extract(payload,'$.spell')=100780", (since,)).fetchone()[0]
print(f"Tiger Palm assists {len(assists)} (guaranteed {sum(1 for a in assists if a[2].startswith('460127'))}, chance {sum(1 for a in assists if a[2]=='chance')}); same-cast pairs {pairs}; Tiger Palm 100780 casts (rotation cast events; only the monks cast it) {tp}")
