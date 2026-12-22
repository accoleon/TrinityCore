#!/bin/bash
# delete.sh SLICE SUFFIX...: the staged parties of these suffixes, deleted
cd /home/accoleon/wowmidnight; S=$1; shift
for s in "$@"; do for n in Viadok Kukokarn Tuflashor Tretrarrei Saedraglia; do tools/observe/observe $S console "bots delete $n$s" 2>&1 | tail -1 | cut -c1-90; done; done
