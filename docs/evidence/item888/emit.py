import subprocess, sys
def q(sql, db="world"):
    r = subprocess.run(["docker","exec","-i","wow-slice-888-db","mysql","-uroot","-ptrinitycore","-N","-B","--raw",db], input=sql, capture_output=True, text=True)
    if r.returncode: sys.exit(r.stderr)
    return [l.split("\t") for l in r.stdout.splitlines()]
def dump(t):
    r = subprocess.run(["docker","exec","wow-slice-888-db","mysqldump","-uroot","-ptrinitycore","--no-create-info","--complete-insert","--compact","--skip-extended-insert","--skip-tz-utc","world_d",t], capture_output=True, text=True)
    if r.returncode: sys.exit(r.stderr)
    return [l for l in r.stdout.splitlines() if l.startswith("INSERT")]
KEYS={"spell_script_names":["spell_id","ScriptName"],"creature_loot_template":["Entry","ItemType","Item"]}
tables=open("/tmp/888tables").read().split()
out=[]
out.append("""-- Item 888: targeted port of stefalwow 561180f3bb Mardum (map 1481) world data:
--   sql/custom/world/Spells/Generic.sql, sql/custom/world/World/BrokenIsles/Mardum/Mardum_{CreatureText,LootInfo,Main,Spawns}.sql.
-- Generated as the row delta of those files applied to a copy of this tip's world tables (rows whose only
-- difference is VerifiedBuild skipped; stefalwow's VerifiedBuild kept on the rows it adds or changes), then:
--  * not ported: quest_objectives (column-shifted ConditionalAmount), the 40077 demons 98482/98483/98484/98486/98497,
--    scene 1116 and Kayn 93011's gossip (item 877's scope), the 39663 fly-off/despawn SAI of the shared Foothold
--    Kayn 93127 (ids 11-19), Kor'vas 99045, Cyana 96420, Allari 96655 and Izal 96653 (the escort is per-player in C++),
--    the always-visible flag on existing spawns, the deletes of map-1594 gameobjects in stefalwow's GO guid range,
--    of the difficulty-1 rows and of the 95226 loot rows, the shared Fel Hammer spider spawns 100333/100334
--    (Tyranna's swarm summons at their positions), and duplicates of our spawns (Fel Hammer 70707264-70707326,
--    Izal 70033074, tome 70707071 - ours kept);
--  * phases: the new spawns' always-visible flag is cleared - outside the non-cosmetic Mardum phases
--    (5310/5311 area 7741, 5084/5077 area 7754, 102 area 7749; Phase.db2 flags 0x4) the player's Mardum phases are
--    cosmetic (0x10) and phase-0 spawns are seen without it;
--  * guids: creature 70032949+N -> 70708000+N and 70064292+N -> 70708400+N; gameobject 70004527+N -> 70708000+N
--    (its GO range holds upstream map-1594 rows on this tip) and 70012795+N -> 70708100+N.
""")
for t in tables:
    n=int(q(f"SELECT COUNT(*) FROM world_d.`{t}`")[0][0]); g=int(q(f"SELECT COUNT(*) FROM world_g.`{t}`")[0][0])
    if not n and not g: continue
    pk=[r[0] for r in q(f"SELECT COLUMN_NAME FROM information_schema.KEY_COLUMN_USAGE WHERE TABLE_SCHEMA='world' AND TABLE_NAME='{t}' AND CONSTRAINT_NAME='PRIMARY' ORDER BY ORDINAL_POSITION")] or KEYS[t]
    out.append(f"\n-- {t}: {n} row(s) added or replaced, {g} removed")
    for src in ("world_g","world_d"):
        cnt = g if src=="world_g" else n
        if not cnt: continue
        tup="CONCAT('(',"+",',',".join(f"QUOTE(`{c}`)" for c in pk)+",')')"
        vals=[r[0] for r in q(f"SELECT {tup} FROM {src}.`{t}` ORDER BY "+",".join(f"`{c}`" for c in pk))]
        cols=",".join(f"`{c}`" for c in pk)
        for i in range(0,len(vals),50):
            out.append(f"DELETE FROM `{t}` WHERE ({cols}) IN ({','.join(vals[i:i+50])});")
    if n:
        out.extend(dump(t))
open(sys.argv[1],'w').write("\n".join(out)+"\n")
print("lines", len(out))
