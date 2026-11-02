-- Every live vendor leg near Goldshire, scored by the rule the fix adds:
-- detour = |bot->vendor| + |vendor->heading| - |bot->heading|, heading = the
-- router's last leg destination for that bot (<= 120 s before the vendor leg).
-- Run: sqlite3 -header "file:<bots-events.sqlite.v2.20261102T212302Z>?mode=ro&immutable=1" < live-replay.sql
WITH v AS (SELECT id, guid, t, x, y, json_extract(payload,'$.dst_x') vx, json_extract(payload,'$.dst_y') vy
             FROM event WHERE subsystem='Travel' AND feature='steer' AND json_extract(payload,'$.caller')='vendor'
              AND map=0 AND abs(x+9460)<80 AND abs(y-60)<80),
     r AS (SELECT v.*, (SELECT json_extract(e.payload,'$.dst_x')||','||json_extract(e.payload,'$.dst_y') FROM event e
                         WHERE e.guid=v.guid AND e.t<=v.t AND e.t>v.t-120000 AND e.subsystem='Travel' AND e.feature='steer'
                           AND json_extract(e.payload,'$.caller')='router' ORDER BY e.t DESC LIMIT 1) hd FROM v),
     s AS (SELECT *, CAST(substr(hd,1,instr(hd,',')-1) AS REAL) hx, CAST(substr(hd,instr(hd,',')+1) AS REAL) hy FROM r)
SELECT guid bot, strftime('%m-%d %H:%M:%S',t/1000,'unixepoch') utc, round(x,1)||','||round(y,1) pos,
       round(vx,1)||','||round(vy,1) vendor, round(hx,1)||','||round(hy,1) heading,
       round(sqrt((vx-x)*(vx-x)+(vy-y)*(vy-y)),1) d_vendor, round(sqrt((hx-x)*(hx-x)+(hy-y)*(hy-y)),1) d_heading,
       round(sqrt((vx-x)*(vx-x)+(vy-y)*(vy-y)) + sqrt((hx-vx)*(hx-vx)+(hy-vy)*(hy-vy)) - sqrt((hx-x)*(hx-x)+(hy-y)*(hy-y)),1) detour_yd
  FROM s ORDER BY guid, t;
