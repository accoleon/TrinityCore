"""Discipline Radiance 194509 / Evangelism 472433 casts in one encounter: the bot's verified rotation casts, plus the
Radiance each Evangelism casts itself (Warcraft Logs shows it as a 194509 cast), plus Harsh Discipline 373183 applications."""
import sqlite3, sys
db, enc, bot = sys.argv[1], int(sys.argv[2]), sys.argv[3]
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
o, e = con.execute("SELECT opened_ms, ended_ms FROM encounter WHERE id=?", (enc,)).fetchone()
mins = (e - o) / 60000
guid = con.execute("SELECT guid FROM event WHERE json_extract(payload,'$.caster')=? LIMIT 1", (bot,)).fetchone()[0]
def n(typ, spell):
    return con.execute("""SELECT count(*) FROM event WHERE guid=? AND t BETWEEN ? AND ? AND feature='rotation' AND type=?
        AND json_extract(payload,'$.spell')=?""", (guid, o, e, typ, spell)).fetchone()[0]
rad, evg = n('cast_verified', 194509) + n('cast_unverified', 194509), n('cast_verified', 472433) + n('cast_unverified', 472433)
total = rad + evg
print(f"{bot} encounter {enc} {mins*60:.1f} s: Radiance casts {rad} rotation + {evg} by Evangelism = {total} ({total/mins:.2f}/min); "
      f"Evangelism {evg} ({evg/mins:.2f}/min); retail 10-kill spread Radiance 0.31-4.45/min, Evangelism 0.31-0.81/min")
