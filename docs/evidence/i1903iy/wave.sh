#!/bin/bash
# wave.sh OUT 'SUFFIX...': parties staged one after another; first letter t or k = +24, else +20; n = Nalorakk, else Sentinel of Winter;
# each party is put at its boss once its keystone's running row is in Bots.log. Run from the repository root.
set -uo pipefail
O=$1; D=stacks/active/i1903iy/tree/docs/evidence/i1903ea; L=stacks/active/i1903iy/logs/worldserver; mkdir -p "$O"
ALL=$2
# A brazier teleport under way at the placement takes a member away again: any member far from the boss 8 s later has its party placed again.
stray() { for b in Viadok Kukokarn Tuflashor Tretrarrei Saedraglia; do tools/observe/observe i1903iy console "bots position $b$1" 2>&1 | grep -oE "online at \([0-9.]+, -[0-9.]+" | tr -d "(,-" | awk '{x=$3-4545;y=$4-5275; if (x*x+y*y>16900) print "stray"}'; done; }
sender() {
    declare -A left; for s in $ALL; do left[$s]=1; done
    for i in $(seq 1 700); do
        [ ${#left[@]} = 0 ] && break
        for s in "${!left[@]}"; do
            grep -qhE "Bot '[A-Za-z]+$s' keystone: .* running" "$L"/Bots*.log || continue
            case $s in n?) a="13 1 3209";; *) a=3208;; esac
            r=$(tools/observe/observe i1903iy console "bots atboss Viadok$s $a" 2>&1 | grep -o 'atboss.*' | tail -1)
            echo "$(date +%s) $s $r"
            case $r in *FAILED*|"") continue;; esac
            case $s in n?) unset "left[$s]"; continue;; esac
            tools/observe/observe i1903iy wait --for 8 >/dev/null 2>&1
            if [ -n "$(stray $s)" ]; then echo "$(date +%s) $s stray member, placed again"; else unset "left[$s]"; fi
        done
        tools/observe/observe i1903iy wait --for 2 >/dev/null 2>&1
    done
    echo "$(date +%s) never placed: ${!left[*]}"
}
sender > "$O/atboss.txt" & S=$!
for s in $ALL; do
    k=20; case $s in t?|k?) k=24;; esac
    nice -n 10 ./stack.sh stage i1903iy "$PWD/$D/den-key$k.stage" --suffix $s > "$O/stage-$s.txt" 2>&1; echo "$(date +%s) $s staged rc=$?"
done
wait $S
