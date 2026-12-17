#!/usr/bin/env python3
"""Pool the lust_moment.py tables of the waves per side (item 1780).

usage: pooled.py <side label> <wave table>... -- <side label> <wave table>...

Groups the pulls by boss and by the raid's staged boss (a Twin Fangs pull of a Nek'zali raid, `Doukrath*`, is the run's
second boss), and prints per group and side: pulls, lust moment median and range, pulls with the lust inside the retail
spread (2.1 .. 14.9 s), trash casts, kill median and worst, deaths, first-20 s damage median, lust-window damage median.
"""
import statistics
import sys

SPREAD = (2.1, 14.9)


def read(path):
    rows = []
    for line in open(path):
        parts = line.split()
        if not parts or not parts[0].isdigit():
            continue
        boss = "Nek'zali" if parts[1] == "Nek'zali" else "Twin Fangs"
        rest = parts[3:] if boss == "Nek'zali" else parts[4:]
        raid = parts[2] if boss == "Nek'zali" else parts[3]
        lust = None if rest[0] == "-" else float(rest[0])
        tail = line.split()[-8:]
        dmg_lust, dmg20, first_hit, kill_s, deaths, result = tail[-6], tail[-5], tail[-4], tail[-3], tail[-2], tail[-1]
        rows.append(dict(boss=boss, raid=raid, lust=lust, dmg_lust=None if dmg_lust == "-" else float(dmg_lust),
                         dmg20=float(dmg20), kill=float(kill_s), deaths=int(deaths), line=line))
    return rows


def main():
    args = sys.argv[1:]
    sides = []
    while args:
        label, args = args[0], args[1:]
        files = []
        while args and args[0] != "--":
            files.append(args[0])
            args = args[1:]
        args = args[1:]
        sides.append((label, [r for f in files for r in read(f)]))
    med = lambda xs: statistics.median(xs) if xs else float("nan")
    for group in ("Nek'zali (first boss)", "Twin Fangs (first boss)", "Twin Fangs (second boss, Nek'zali raids)"):
        print(group)
        for label, rows in sides:
            sel = [r for r in rows if (group.startswith("Nek") and r["boss"] == "Nek'zali")
                   or (group.startswith("Twin Fangs (first") and r["boss"] == "Twin Fangs" and r["raid"].startswith("Gelchanes"))
                   or (group.startswith("Twin Fangs (second") and r["boss"] == "Twin Fangs" and r["raid"].startswith("Doukrath"))]
            if not sel:
                print(f"  {label:<8} no pulls")
                continue
            ls = [r["lust"] for r in sel if r["lust"] is not None]
            inside = sum(1 for x in ls if SPREAD[0] <= x <= SPREAD[1])
            print(f"  {label:<8} pulls {len(sel):>2}; lust median {med(ls):5.2f} s [{min(ls):.2f} .. {max(ls):.2f}], in the retail spread "
                  f"{inside}/{len(sel)}; kill median {med([r['kill'] for r in sel]):6.1f} s worst {max(r['kill'] for r in sel):6.1f} s; "
                  f"deaths {sum(r['deaths'] for r in sel)}; dmg20 median {med([r['dmg20'] for r in sel]):5.1f} M; "
                  f"lust window median {med([r['dmg_lust'] for r in sel if r['dmg_lust']]):6.1f} M")


if __name__ == "__main__":
    main()
