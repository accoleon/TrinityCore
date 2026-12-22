#!/bin/bash
# wave.sh OUT 'SUFFIX...': parties staged one after another; first letter k or j = +24, else +20;
# each party is put at its boss once its keystone's running row is in Bots.log. Run from the repository root.
set -uo pipefail
O=$1; D=stacks/active/i1903jc/tree/docs/evidence/i1903ea; L=stacks/active/i1903jc/logs/worldserver; mkdir -p "$O"
ALL=$2
# A brazier teleport under way at the placement takes a member away again: any member far from the boss 8 s later has its party placed again.
stray() { for b in Viadok Kukokarn Tuflashor Tretrarrei Saedraglia; do tools/observe/observe i1903jc console "bots position $b$1" 2>&1 | grep -oE "online at \([0-9.]+, -[0-9.]+" | tr -d "(,-" | awk '{x=$3-4992;y=$4-4850; if (x*x+y*y>16900) print "stray"}'; done; }
sender() {
    declare -A left; for s in $ALL; do left[$s]=1; done
    for i in $(seq 1 700); do
        [ ${#left[@]} = 0 ] && break
        for s in "${!left[@]}"; do
            grep -qhE "Bot '[A-Za-z]+$s' keystone: .* running" "$L"/Bots*.log || continue
            a="13 1 3209"
            r=$(tools/observe/observe i1903jc console "bots atboss Viadok$s $a" 2>&1 | grep -o 'atboss.*' | tail -1)
            echo "$(date +%s) $s $r"
            case $r in *FAILED*|"") continue;; esac
            tools/observe/observe i1903jc wait --for 8 >/dev/null 2>&1
            if [ -n "$(stray $s)" ]; then echo "$(date +%s) $s stray member, placed again"; else unset "left[$s]"; fi
        done
        tools/observe/observe i1903jc wait --for 2 >/dev/null 2>&1
    done
    echo "$(date +%s) never placed: ${!left[*]}"
}
sender > "$O/atboss.txt" & S=$!
for s in $ALL; do
    k=20; case $s in k?|j?) k=24;; esac
    nice -n 10 ./stack.sh stage i1903jc "$PWD/$D/den-key$k.stage" --suffix $s > "$O/stage-$s.txt" 2>&1; echo "$(date +%s) $s staged rc=$?"
done
wait $S
# At +24 Loa Speaker Nanea's trial before the boss ends the party: once she is engaged a second command removes her, and the party's first pull is Nalorakk.
for s in $ALL; do
    case $s in k?|j?) ;; *) continue;; esac
    for i in $(seq 1 12); do
        # A party already on Nalorakk is left alone: the command would take it out of its pull.
        grep -q "Nalorakk: engaged by .*$s\$" "$L/Server.log" && break
        r=$(tools/observe/observe i1903jc console "bots atboss Viadok$s 13 1 3209" 2>&1 | grep -o 'Nanea x1' | tail -1)
        echo "$(date +%s) $s second placement: ${r:-Nanea immune}"
        [ -n "$r" ] && break
        tools/observe/observe i1903jc wait --for 5 >/dev/null 2>&1
    done
done >> "$O/atboss.txt"
