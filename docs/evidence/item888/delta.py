import subprocess, sys
def q(sql, db="world"):
    r = subprocess.run(["docker","exec","-i","wow-slice-888-db","mysql","-uroot","-ptrinitycore","-N","-B",db],
                       input=sql, capture_output=True, text=True)
    if r.returncode: sys.exit(r.stderr)
    return [l.split("\t") for l in r.stdout.splitlines()]
tables = open("/tmp/888tables").read().split()
q("DROP DATABASE IF EXISTS world_d; CREATE DATABASE world_d; DROP DATABASE IF EXISTS world_g; CREATE DATABASE world_g;")
IGN = {"VerifiedBuild"}
for t in tables:
    cols = [r[0] for r in q(f"SELECT COLUMN_NAME FROM information_schema.COLUMNS WHERE TABLE_SCHEMA='world' AND TABLE_NAME='{t}' ORDER BY ORDINAL_POSITION")]
    pk = [r[0] for r in q(f"SELECT COLUMN_NAME FROM information_schema.KEY_COLUMN_USAGE WHERE TABLE_SCHEMA='world' AND TABLE_NAME='{t}' AND CONSTRAINT_NAME='PRIMARY' ORDER BY ORDINAL_POSITION")]
    cmp = " AND ".join(f"w.`{c}` <=> s.`{c}`" for c in cols if c not in IGN)
    pkc = " AND ".join(f"w.`{c}` <=> s.`{c}`" for c in pk) if pk else cmp
    q(f"CREATE TABLE world_d.`{t}` LIKE world.`{t}`; INSERT INTO world_d.`{t}` SELECT s.* FROM world_s.`{t}` s WHERE NOT EXISTS (SELECT 1 FROM world.`{t}` w WHERE {cmp});"
      f"CREATE TABLE world_g.`{t}` LIKE world.`{t}`; INSERT INTO world_g.`{t}` SELECT w.* FROM world.`{t}` w WHERE NOT EXISTS (SELECT 1 FROM world_s.`{t}` s WHERE {pkc});")
    d = q(f"SELECT COUNT(*) FROM world_d.`{t}`")[0][0]; g = q(f"SELECT COUNT(*) FROM world_g.`{t}`")[0][0]
    print(f"{t}: changed/new={d} gone={g} pk={pk}")
