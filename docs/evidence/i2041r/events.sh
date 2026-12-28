F=$1   # a bots-events.sqlite; the last run in it
Q() { sqlite3 -readonly -separator ' | ' "$F" "with r as (select max(run_id) m from run) $1"; }
echo "== quests: turned in, and every credit the controller gave itself"
Q "select b.name,type,json_extract(payload,'\$.quest'),count(*) from event_row e join bot b using(guid),r where run_id=m and b.name like '%cred' and feature='quest' and type in ('turned_in','direct_credit','mechanic_skip','given_up') group by 1,2,3 order by 1,min(t)"
echo "== credits by interaction kind"
Q "select b.name,json_extract(payload,'\$.quest') q,type,json_extract(payload,'\$.kind') k,json_extract(payload,'\$.result') x,json_extract(payload,'\$.submenu_picks'),count(*) from event_row e join bot b using(guid),r where run_id=m and b.name like '%cred' and feature='interact' and json_extract(payload,'\$.quest') in (91874,86837,90537,39776) group by 1,2,3,4,5,6 order by 1,2,min(t)"
echo "== objectives of the four quests"
Q "select b.name,json_extract(payload,'\$.quest') q,json_extract(payload,'\$.object') o,max(json_extract(payload,'\$.to')),json_extract(payload,'\$.required') from event_row e join bot b using(guid),r where run_id=m and b.name like '%cred' and feature='quest' and type='objective' and json_extract(payload,'\$.quest') in (91874,86837,90537,39776) group by 1,2,3"
echo "== most Guide.step.open in any 10 s, per bot"
Q "select name,max(n) from (select b.name name,(select count(*) from event_row f where f.guid=e.guid and f.run_id=e.run_id and f.feature='step' and f.type='open' and f.t>=e.t and f.t<e.t+10000) n from event_row e join bot b using(guid),r where run_id=m and b.name like '%cred' and feature='step' and type='open') group by 1"
echo "== failed steps, stops, idle rotations, deaths"
Q "select b.name,feature||'.'||type,substr(payload,1,230),count(*) from event_row e join bot b using(guid),r where run_id=m and b.name like '%cred' and (type in ('failed','stopped','died','parked') or json_extract(payload,'\$.kind')='idle_rotation') group by 1,2,3 order by 1,min(t) limit 30"
echo "== last step"
Q "select b.name,max(t)-(select min(t) from event_row where run_id=r.m),substr(payload,1,190),cast(x as int)||','||cast(y as int)||','||cast(z as int) from event_row e join bot b using(guid),r where run_id=m and b.name like '%cred' and feature='step' and type='open' group by 1"
