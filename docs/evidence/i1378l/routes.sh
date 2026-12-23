#!/bin/sh
# Prints the router's plan for each trip; usage: routes.sh <slice> <bot> <trips file>
# A trip line is: name fromMap fromX fromY fromZ toMap toX toY toZ
while read -r n fm fx fy fz tm tx ty tz; do
    case "$n" in ''|'#'*) continue ;; esac
    echo "== $n"
    tools/observe/observe "$1" console "bots router plan $2 $tm $tx $ty $tz $fm $fx $fy $fz" </dev/null
done < "$3"
