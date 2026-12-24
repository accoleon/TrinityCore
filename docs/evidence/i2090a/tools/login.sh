#!/bin/bash
# login.sh <char> <label>: one client login on slice i2090a; prints ANSWERED or FROZE and stops the client.
cd /home/accoleon/wowmidnight; c=$1; l=$2; S=i2090a
R=/home/accoleon/wowmidnight-runtime/evidence/i2090a
if [ -n "$KEEP_OFFSET" ]; then :; fi
W=stacks/active/$S/logs/worldserver/World.pkt; up=$(date -d "$(docker inspect -f {{.State.StartedAt}} wow-$S-worldserver)" +%s); [ -f $W ] && [ $(stat -c %Y $W) -lt $up ] && : > $W; off=$(stat -c %s $W 2>/dev/null || echo 0)
tools/observe/observe $S wait --db "SELECT online=0 FROM characters WHERE name='$c'" --timeout 90 >/dev/null || { echo "$c $l NOT-RUN: still online"; exit 3; }
./client.sh $S launch --character $c > /tmp/i2090a-launch.txt 2>&1 || { tail -5 /tmp/i2090a-launch.txt; }
# a fresh cap each time: a frozen client allocates without bound
docker update --memory 14g --memory-swap 14g wow-$S-client >/dev/null
./client.sh $S enter-world --wait 60 > /tmp/i2090a-enter.txt 2>&1 || tail -3 /tmp/i2090a-enter.txt
ans=FROZE
python3 stacks/active/$S/pkt.py stacks/active/$S/logs/worldserver/World.pkt > /tmp/i2090a-p.txt 2>/dev/null
for i in 1 2 3; do
  if out=$(tools/observe/observe $S wth get $c ping --timeout 12 2>&1); then ans=ANSWERED; break; fi
  mem=$(docker exec -i wow-$S-client sh -c 'ps -eo rss,comm | grep Wow.exe | sort -n | tail -1' 2>/dev/null)
  rss=$(echo $mem | awk '{print int($1/1048576)}')
  [ "${rss:-0}" -ge 8 ] && break
done
mem=$(docker exec -i wow-$S-client sh -c 'ps -eo rss,comm | grep Wow.exe | sort -n | tail -1' 2>/dev/null)
echo "$(date -u +%H:%M:%SZ) $c $l $ans rssKB=${mem:-gone} $(tail -1 <<<"$out" | cut -c1-160)" | tee -a $R/logins.txt
if [ -z "$KEEP" ] || [ $ans = FROZE ]; then ./client.sh $S close >/dev/null 2>&1; fi
dd if=stacks/active/$S/logs/worldserver/World.pkt of=$R/$l.pkt bs=1M iflag=skip_bytes skip=$off status=none
