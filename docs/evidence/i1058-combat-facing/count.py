import re, sys, collections
# usage: count.py <Bots.log files...>
cls = {'Halsey':'warrior','Fanley':'paladin','Kevyn':'hunter','Phillip':'rogue','Jayson':'monk','Wgmage':'mage','Wgdruid':'druid','Vpdkrunf':'deathknight','Elrond':'demonhunter'}
c = collections.Counter(); per = collections.defaultdict(collections.Counter)
seg_strafe=[]; refused_sites=collections.Counter(); packets=collections.Counter(); yields=collections.Counter(); behind=collections.Counter()
for f in sys.argv[1:]:
    for line in open(f, errors='replace'):
        m = re.search(r"Bot '([^']+)' (swing_bad_facing|facing_refused|combat_facing_end|face_hold_end|face_hold backward_move|face_hold):", line)
        if not m: continue
        bot, kind = m.group(1), m.group(2)
        k = cls.get(bot, 'other:'+bot)
        c[kind]+=1; per[k][kind]+=1
        if kind=='swing_bad_facing':
            r=int(re.search(r'refused (\d+)',line).group(1)); per[k]['swing_refused']+=r; c['swing_refused']+=r
            if ' melee_behind 1' in line: behind[k]+=1
        if kind=='facing_refused':
            s=re.search(r'phase (\S+) site (\S+)',line); refused_sites[(s.group(1),s.group(2))]+=1
        if kind=='combat_facing_end':
            p=int(re.search(r'packets (\d+)',line).group(1)); y=int(re.search(r'yields (\d+)',line).group(1))
            per[k]['packets']+=p; c['packets']+=p; per[k]['yields']+=y; c['yields']+=y
            bm=re.search(r'backpedals (\d+)',line)
            if bm: per[k]['backpedals']+=int(bm.group(1)); c['backpedals']+=int(bm.group(1))
            st=int(re.search(r'stationary_ticks (\d+)',line).group(1)); per[k]['stationary_ticks']+=st; c['stationary_ticks']+=st
        if kind=='face_hold_end' and ' strafe 1 ' in line:
            seg_strafe.append(int(re.search(r'segments (\d+)',line).group(1)))
print('totals', dict(c))
print('facing_refused by (phase,site)', dict(refused_sites))
print('swing episodes with melee_behind', dict(behind))
print('strafed casts', len(seg_strafe), 'arcs/strafed cast', round(sum(seg_strafe)/len(seg_strafe),2) if seg_strafe else None)
for k in sorted(per): print(k, dict(per[k]))
