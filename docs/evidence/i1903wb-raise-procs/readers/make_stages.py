"""Writes gather.stage (16 whole keys, for the second gather) and raise.stage (8 parties before the stairs, 8 at the ridge) from the older sets' stage files.
make_stages.py VN_SET STAIRS_SET RIDGE_SET OUT_DIR"""
import re, sys
from pathlib import Path


def parties(path):
    """The file's parties, each with its bots, in order: [(suffix, text)]."""
    text = Path(path).read_text()
    blocks = [b.rstrip() + "\n" for b in re.split(r"(?m)^(?=(?:bot|party) )", text)[1:]]
    out, bots = [], []
    for b in blocks:
        b = re.sub(r"(?m)^#.*\n?", "", b)
        if b.startswith("bot "):
            bots.append(b)
            continue
        names = b.split("\n")[0].split(" ", 1)[1].split(",")
        out.append((names[0], "\n".join(bots) + "\n" + b))
        bots = []
    return out


def renamed(party, new):
    """A party again under another last letter."""
    old = party[0][-2:]
    return re.sub(rf"(?m)^(bot \w+?){old} ", rf"\g<1>{new} ", re.sub(rf"(?m)^party .*$", lambda m: re.sub(rf"{old}(?=,|$)", new, m[0]), party[1]))


vn, stairs, ridge = (parties(p) for p in sys.argv[1:4])
out = Path(sys.argv[4])
gather = [t for _, t in vn] + [renamed(vn[0], "po"), renamed(vn[1], "pp")]
head = "# {}: readers/make_stages.py.\n\n"
(out / "gather.stage").write_text(head.format("Sixteen keys at +21 from the entrance on route log-22980036, for the second gather") + "\n".join(gather[:16]))
(out / "raise.stage").write_text(head.format("Eight parties before the stairs and eight before the ridge's pack, +21") + "\n".join([t for _, t in stairs[:8]] + [t for _, t in ridge[:8]]))
print(len(gather), len(stairs), len(ridge))
