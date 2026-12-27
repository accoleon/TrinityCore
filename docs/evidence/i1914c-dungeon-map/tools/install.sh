#!/bin/bash
# install.sh SLICE : the sampler into the slice's own worldserver container (used from the next start on)
docker cp /home/accoleon/wowmidnight-runtime/i1914c-work/prof/sampler.so wow-$1-worldserver:/usr/local/lib/sampler.so
T=$(mktemp -d); echo /usr/local/lib/sampler.so > $T/ld.so.preload; docker cp $T/ld.so.preload wow-$1-worldserver:/etc/ld.so.preload
docker exec wow-$1-worldserver cat /etc/ld.so.preload
