#!/bin/bash
# dberrors.sh BASE.log NEW.log: kinds of DBErrors.log lines only the second file has (numbers and GUIDs removed)
n() { sed -E 's/Creature[0-9]+-[0-9A-Fx]+-[0-9A-Fa-fx]+/Creature#/g; s/[0-9]{4}-[0-9-]+[ _T][0-9:.]+//; s/[0-9a-fx]{6,}/#/g; s/-?[0-9]+(\.[0-9]+)?/N/g' "$1" | sort -u; }
echo "lines: $(wc -l < "$1") / $(wc -l < "$2"); kinds only in the second: $(comm -13 <(n "$1") <(n "$2") | wc -l)"
comm -13 <(n "$1") <(n "$2") | cut -c1-300
