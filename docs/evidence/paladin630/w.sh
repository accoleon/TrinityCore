# usage: w "<lua>" ; prints json of reply
w(){ local out REQ line; out=$(tools/observe/observe slice-paladin630 console ".wth eval Andra $1"); REQ=$(sed -n 's/.*wth req=\([0-9]*\) ->.*/\1/p' <<<"$out"); [ -n "$REQ" ] || { echo "REFUSED: $out"; return 1; }; tools/observe/observe slice-paladin630 wait --grep "WTH reply req=$REQ " --from boot --timeout 40 | grep -o 'ok=.*' | tail -1; }
