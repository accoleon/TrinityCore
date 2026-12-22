#!/bin/bash
# delete.sh SUFFIX...: deletes the staged parties
cd /home/accoleon/wowmidnight; f=/tmp/i1903ix-delete.stage; : > $f
for s in "$@"; do for n in Kukokarn Saedraglia Tretrarrei Tuflashor Viadok; do echo ".bots delete $n$s" >> $f; done; done
nice -n 10 ./stack.sh stage i1903ix $f 2>&1 | tail -3
