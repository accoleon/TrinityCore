"""need_lib.py: the healer's spell groups and the tenths of a second a cast or its global cooldown occupies"""
DMG = {51505, 470411, 188443, 188196, 188389}; HEAL = {1064, 77472, 8004, 61295, 73685}; TOT = {5394, 444995, 1267068, 98008, 108280, 383013}; OFF = {378081, 108271, 79206, 57994, 58875, 114052, 108287, 2825, 32182, 33697}
def grp(s): return 'damage' if s in DMG else 'heal' if s in HEAL else 'totem' if s in TOT else 'other'
def occ(r):
    oc = [0] * (int(r['end'] * 10) + 60)
    for t, s in r['casts']:
        if s in OFF: continue
        for i in range(max(0, int(t * 10)), min(len(oc), int((t + 1.2) * 10))): oc[i] = 1
    if r['side'] == 'ours':   # our log times the begin of a heal; its cast time is not a row
        for t, s in r['casts']:
            if s in (1064, 77472, 8004):
                for i in range(max(0, int(t * 10)), min(len(oc), int((t + 1.66) * 10))): oc[i] = 1
    for a, b, s, ok in r['holds']:
        for i in range(max(0, int(a * 10)), min(len(oc), int(b * 10) + 1)): oc[i] = 1
    return oc
