#!/bin/bash
# login.sh <char> <label>: one client login; prints ANSWERED or FROZE, leaves an answering client in the world.
cd /home/accoleon/wowmidnight; c=$1; l=$2; S=i2090c
./client.sh $S close >/dev/null 2>&1
tools/observe/observe $S wait --db "SELECT SUM(online)=0 FROM characters WHERE account=1" --timeout 90 >/dev/null || { echo "$c $l NOT-RUN: still online"; exit 3; }
docker update --memory 14g --memory-swap 14g wow-$S-client >/dev/null
./client.sh $S launch --character $c ${ENTER:-} > /tmp/$S-launch.txt 2>&1 || tail -5 /tmp/$S-launch.txt
docker update --memory 14g --memory-swap 14g wow-$S-client >/dev/null
./client.sh $S enter-world --wait 60 > /tmp/$S-enter.txt 2>&1 || tail -3 /tmp/$S-enter.txt
ans=FROZE
for i in 1 2 3; do
  if out=$(tools/observe/observe $S wth get $c ping --timeout 12 2>&1); then ans=ANSWERED; break; fi
  rss=$(docker exec -i wow-$S-client sh -c 'ps -eo rss,comm | grep Wow.exe | sort -n | tail -1' 2>/dev/null | awk '{print int($1/1048576)}')
  [ "${rss:-0}" -ge 8 ] && break
done
mem=$(docker exec -i wow-$S-client sh -c 'ps -eo rss,comm | grep Wow.exe | sort -n | tail -1' 2>/dev/null)
echo "$(date -u +%H:%M:%SZ) $c $l $ans rssKB=${mem:-gone} $(tail -1 <<<"$out" | cut -c1-140)" | tee -a stacks/active/$S/tree/docs/evidence/i2090c/logins.txt
[ $ans = FROZE ] && ./client.sh $S close >/dev/null 2>&1
