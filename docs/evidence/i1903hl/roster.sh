#!/bin/bash
# roster.sh delete|stage SUFFIX...: deletes the staged parties of these suffixes from slice i1903hl, or stages den-key24.stage once for each
set -u
cd /home/accoleon/wowmidnight; S=stacks/active/i1903hl/tree/docs/evidence/i1903hl; op=$1; shift
if [ "$op" = delete ]; then
  f=/tmp/hl/del-$1.stage; : > "$f"
  for s in "$@"; do for n in Viadok Kukokarn Tuflashor Tretrarrei Saedraglia; do echo ".bots delete $n$s" >> "$f"; done; done
  ./stack.sh stage i1903hl "$f" 2>&1 | tail -1
else
  for s in "$@"; do ./stack.sh stage i1903hl $S/den-key24.stage --suffix "$s" 2>&1 | tail -1 | cut -c1-160; done
fi
