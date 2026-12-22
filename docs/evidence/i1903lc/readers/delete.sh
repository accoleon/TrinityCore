#!/bin/bash
# delete.sh SUFFIX...: the staged parties of these suffixes, both groups' names, deleted
cd /home/accoleon/wowmidnight
for s in "$@"; do for n in Kedrel Braev Gelvein Gouglor Tethou Viadok Kukokarn Tuflashor Tretrarrei Saedraglia; do tools/observe/observe i1903lc console "bots delete $n$s" 2>&1 | tail -1 | cut -c1-90; done; done
