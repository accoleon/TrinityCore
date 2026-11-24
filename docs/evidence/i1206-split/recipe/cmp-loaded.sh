#!/bin/bash
# cmp-loaded.sh <ref.log> <new.log>: compare '>> Loaded' lines with the ms stripped, and the ERROR lines with numbers kept
norm() { grep '>> Loaded' "$1" | sed -E 's/ (in )?[0-9.]+( ?(ms|s))?\.?$//; s/^[0-9: -]*//'; }
echo "loaded lines: ref $(norm $1 | wc -l) new $(norm $2 | wc -l)"
diff <(norm $1) <(norm $2) && echo "loaded counts: identical"
err() { grep 'ERROR' "$1" | sed -E 's/^[0-9: -]*//; s/player=[A-Za-z]+/player=NAME/'; }
echo "ERROR lines: ref $(err $1 | wc -l) new $(err $2 | wc -l)"
diff <(err $1 | sort) <(err $2 | sort) && echo "ERROR lines: identical set"
