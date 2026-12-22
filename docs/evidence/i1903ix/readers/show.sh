#!/bin/bash
# show.sh RUN SUFFIX FROM TO : pull/recovery/gate/lead rows, short
python3 "$(dirname $0)/evs.py" $1 $2 $3 $4 pull,recovery,gate,lead,wipe,death,hold,way 2>/dev/null | rg -v "route_skip|pull.stats|move_refused|lead.sight|incoming|target_damage|engaged|patrol_first|melee_gate|way.round|result=learn|pull.power|area_hit|pull.stand |sight_pull|open_refused" | cut -c1-${5:-330}
