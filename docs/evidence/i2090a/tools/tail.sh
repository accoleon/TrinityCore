#!/bin/bash
# tail.sh <label> <entry...>: entries are spell:type (type 1, 81, c1); resend exactly that list
W=/home/accoleon/wowmidnight/stacks/active/i2090a/logs/worldserver; l=$1; shift
python3 - "$@" > $W/pettail <<'P'
import sys,struct
e=[a.split(':') for a in sys.argv[1:]]
b=struct.pack('<III',len(e),0,0)+b''.join(struct.pack('<I',int(s)|int(t,16)<<24) for s,t in e)
import os; print(b.hex()+os.environ.get("TAILX",""))
P
bash /home/accoleon/wowmidnight/stacks/active/i2090a/send.sh "$l" "tail: $*"; rm -f $W/pettail
