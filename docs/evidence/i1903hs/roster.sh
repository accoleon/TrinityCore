#!/bin/bash
# roster.sh delete|stage SUFFIX...: deletes the staged parties of these suffixes from slice i1903hs, or stages den-key24.stage once for each
set -u
cd /home/accoleon/wowmidnight; S=stacks/active/i1903hs/tree/docs/evidence/i1903hs; op=$1; shift
if [ "$op" = delete ]; then
  f=/tmp/hs/w/del-$1.stage; : > "$f"
  for s in "$@"; do for n in Viadok Kukokarn Tuflashor Tretrarrei Saedraglia; do echo ".bots delete $n$s" >> "$f"; done; done
  ./stack.sh stage i1903hs "$f" 2>&1 | tail -1
else
  for s in "$@"; do ./stack.sh stage i1903hs $S/den-key24.stage --suffix "$s" 2>&1 | tail -1 | cut -c1-160; done
fi
