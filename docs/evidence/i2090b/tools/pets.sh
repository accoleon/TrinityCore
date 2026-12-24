#!/bin/bash
# pets.sh <char> <slot>...: the client's record of each stable slot (1-based), then the active pets' list
cd /home/accoleon/wowmidnight; c=$1; shift
for s in "$@"; do tools/observe/observe i2090b wth eval $c "local p=C_StableInfo.GetStablePetInfo($s) if not p then return 'none' end local r={} for k,v in pairs(p) do if type(v)~='table' then r[k]=v end end return r" 2>&1 | grep results | sed "s/^/slot $s: /"; done
