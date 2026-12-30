#!/bin/bash
# bench.sh <dir> <pairs>: alternating boots of worldserver.before and worldserver.after; per boot the container log, DBErrors.log and VmHWM
E=/home/accoleon/wowmidnight-runtime/evidence/i2160ws; W=/home/accoleon/wowmidnight/stacks/active/i2160ws; C=wow-i2160ws-worldserver
O=$E/$1; mkdir -p $O; cd /home/accoleon/wowmidnight
for i in $(seq 1 $2); do for v in before after; do
  docker stop -t 60 $C >/dev/null || exit 1
  rm -f $W/server/bin/worldserver $W/logs/worldserver/DBErrors.log; cp $E/worldserver.$v $W/server/bin/worldserver
  L0=$(cut -d' ' -f1 /proc/loadavg); docker start $C >/dev/null || exit 1
  S=$(docker inspect -f '{{.State.StartedAt}}' $C)
  timeout 90 docker logs -f --since $S $C 2>&1 | grep -am1 'World initialized' >/dev/null
  P=$(docker inspect -f '{{.State.Pid}}' $C); P=$(for p in $P $(pgrep -P $P); do grep -qs '^Name:.*worldserver' /proc/$p/status && echo $p; done | tail -1)
  H=$(awk '/VmHWM/{print $2}' /proc/$P/status)
  docker logs --timestamps --since $S $C > $O/$v$i.log 2>&1; cp $W/logs/worldserver/DBErrors.log $O/$v$i.dberrors
  T=$(python3 - "$S" $O/$v$i.log <<'Y'
import sys,re
from datetime import datetime
p=lambda s: datetime.fromisoformat(re.sub(r'(\.\d{6})\d*Z','\\1+00:00',s) if '.' in s else s)
def q(s):
    a,b=s.rstrip('Z').split('.'); return datetime.fromisoformat(a).timestamp()+float('0.'+b)
print(round(q([l for l in open(sys.argv[2],errors='replace') if 'World initialized' in l][0].split()[0])-q(sys.argv[1]),2))
Y
)
  echo "$v $i start=$S seconds=$T vmhwm_kb=$H load=$L0" | tee -a $O/boots.txt
done; done
