#!/bin/sh
# setkeys.sh Key=value ...: set Bot.Timeline.* keys in the slice's bots.conf and restart the worldserver (keys are read at boot)
C=/home/accoleon/wowmidnight/stacks/active/slice-i1033/configs/bots.d/bots.conf
for kv in "$@"; do k=${kv%%=*}; v=${kv#*=}; sed -i "s/^Bot.Timeline.$k = .*/Bot.Timeline.$k = $v/" $C; grep "^Bot.Timeline.$k = " $C; done
cd /home/accoleon/wowmidnight && ./dev-loop.sh --stack slice-i1033 --sql 2>&1 | grep -E "ready again|error"
