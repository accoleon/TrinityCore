#!/bin/bash
# profwave.sh SLICE SUFFIX OUT : stages the 14 parties with a suffix, samples 130 s of the fights, keeps the samples
set -e
cd /home/accoleon/wowmidnight; W=/home/accoleon/wowmidnight-runtime/i1916b-work; L=stacks/active/$1/logs/worldserver
docker cp $W/sampler/sampler.so wow-$1-worldserver:/usr/local/lib/sampler.so
docker exec -u root wow-$1-worldserver sh -c 'echo /usr/local/lib/sampler.so > /etc/ld.so.preload'
docker restart wow-$1-worldserver >/dev/null
tools/observe/observe $1 wait --log Server.log --grep 'ready\.\.\.|World initialized' --from boot --timeout 200 | tail -1
./stack.sh stage $1 $W/set.stage --suffix $2 --timeout 1000 2>&1 | tail -2
echo staged $(date +%T)
tools/observe/observe $1 wait --for 100 | tail -1
rm -f $L/sampler.bin; touch $L/sampler.on
tools/observe/observe $1 wait --for 130 | tail -1
rm -f $L/sampler.on; mkdir -p $W/$3; cp $L/sampler.bin $L/sampler.maps $W/$3/; docker cp wow-$1-worldserver:/usr/local/bin/worldserver $W/$3/worldserver
docker stop -t 60 wow-$1-worldserver >/dev/null; echo done $(date +%T)
