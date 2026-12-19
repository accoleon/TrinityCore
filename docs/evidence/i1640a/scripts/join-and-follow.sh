#!/bin/bash
# the human's join and walk to the puller, repeated from before the raid exists until it holds her; then follows the puller
cd /home/accoleon/wowmidnight
for i in $(seq 1 400); do
  ./client.sh i1640a type ".group join Gardrelvar$1 Andra" >/dev/null 2>&1
  ./client.sh i1640a type ".appear Feldridelx$1" >/dev/null 2>&1
  echo "$(date +%s%3N) pair $i"
done
