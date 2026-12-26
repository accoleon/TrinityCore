#!/bin/bash
# seq.sh ROUND...: rounds one after the other, each with its own place among the waves
cd /home/accoleon/wowmidnight-runtime/i1903wm-work
for x in "$@"; do ../wave-slot.sh r/wave.sh $x $PWD/$x.stage 240 > $x.log 2>&1; done
