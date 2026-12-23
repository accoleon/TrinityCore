#!/bin/bash
# Six hunters turn in Prey hunts at the same time and open each chest or sack at once. The first one turns in fifteen
# and tries a rank 2 decor item of Construct Ali'a after the third (rank 1) and the fourth (rank 2).
# usage: run-turnins.sh <slice> <bot name suffix>
S=$1; X=$2; cd /home/accoleon/wowmidnight || exit 1
con() { tools/observe/observe "$S" console "$1"; }
ids() { tools/observe/observe "$S" db --database world "SELECT QuestID FROM prey_reward_hunt WHERE Difficulty = $1 AND QuestID < 97000 ORDER BY QuestID LIMIT $2" | tail -n +2; }
hunts() { # bot difficulty count chest sack
    local n=0
    for q in $(ids "$2" "$3"); do
        n=$((n + 1))
        for v in add complete reward; do con "bots quest $1 $v $q" >/dev/null; done
        echo "$1 hunt $n quest $q"
        con "prey open $1 $([ $n -le 2 ] && echo "$4" || echo "$5")"
        if [ "$3" -gt 5 ] && { [ $n = 3 ] || [ $n = 4 ]; }; then con "prey buy $1 258181 278126"; fi
    done
    con "prey info $1"
    con "vault info $1" | grep -E "slot.*type 6"
}
hunts "Preywar$X" 1 15 275918 275919 & hunts "Preymage$X" 1 3 275918 275919 &
hunts "Preyhunt$X" 2 3 275822 275917 & hunts "Preypri$X" 2 3 275822 275917 &
hunts "Preypala$X" 3 3 275726 275728 & hunts "Preyrog$X" 3 3 275726 275728 &
wait
