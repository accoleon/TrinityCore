#!/usr/bin/env bash
# Item 560 acceptance: console `.wth` -> client addon -> chunked WTHR -> one `WTH reply` Server.log line.
# Run from the repo root:  bash stacks/active/wthrpc560/tree/docs/evidence/wth-rpc-560/roundtrip.sh
# Needs the slice client in world as Andra. No screenshot/OCR/typing/reload in any read.
set -u
S=wthrpc560; CHAR=Andra
O="tools/observe/observe $S"
TMP=$(mktemp -d); FAIL=0
pass() { echo "PASS case $1: $2"; }
fail() { echo "FAIL case $1: $2"; FAIL=1; }

# rpc <console line>  -> sets REQ and REPLY (the full log line); the wait is armed BEFORE the send
rpc() {
  $O wait --grep 'WTH reply req=' --from now --timeout 40 >"$TMP/w" 2>&1 &
  local wp=$!; sleep 1
  local out; out=$($O console "$1" 2>&1)
  REQ=$(sed -n 's/.*wth req=\([0-9]*\) ->.*/\1/p' <<<"$out" | head -1)
  [ -n "$REQ" ] || { echo "console: $out"; REPLY=""; kill $wp 2>/dev/null; return 1; }
  wait $wp
  REPLY=$(grep -a "WTH reply req=$REQ " "$TMP/w" | tail -1)
  [ -n "$REPLY" ]
}
# field <python expr over j (the parsed json) and ok>
chk() { python3 -I -c '
import json,sys,re
line=sys.argv[1]; m=re.search(r"ok=(\d) json=(.*)$",line); ok=int(m.group(1)); j=json.loads(m.group(2))
sys.exit(0 if eval(sys.argv[2]) else 1)' "$REPLY" "$1"; }

# setup (GM console + one key)
# setup: none (no keypress/typing). The client must be installed with --block and launched --mods Interface.
rpc ".wth do $CHAR target $CHAR" >/dev/null; sleep 1
rpc ".wth get $CHAR ping" && chk 'ok==1 and j["pong"] is True and "build" in j' && pass 1 "req=$REQ $REPLY" || fail 1 "req=${REQ:-?} $REPLY"
rpc ".wth get $CHAR target" && chk "ok==1 and j['exists'] and j['name']=='$CHAR'" && pass 2 "req=$REQ $REPLY" || fail 2 "req=${REQ:-?} $REPLY"
rpc ".wth get $CHAR questlog" && chk 'ok==1 and 80000 in [q["questID"] for q in j]' && pass 3 "req=$REQ $REPLY" || fail 3 "req=${REQ:-?} $REPLY"
rpc ".wth get $CHAR lfg" && chk 'ok==1 and j["available"] is True' && pass 4 "req=$REQ $REPLY" || fail 4 "req=${REQ:-?} $REPLY"
rpc ".wth eval $CHAR return 1+1" && chk 'ok==1 and j["results"]==[2]' && pass 5 "req=$REQ $REPLY" || fail 5 "req=${REQ:-?} $REPLY"
rpc ".wth eval $CHAR return string.rep('abcdefghij',100)" && chk 'ok==1 and j["results"]==["abcdefghij"*100]' && pass 6 "req=$REQ (1000-byte string, ${#REPLY} char line) reassembled" || fail 6 "req=${REQ:-?}"
rpc ".wth get $CHAR questlog" && chk 'ok==1' && pass "6b" "questlog reply json bytes=$(sed 's/.*json=//' <<<"$REPLY" | wc -c)" || fail 6b "questlog"
# 7 forgery: the eval makes the client itself send a WTHQ message
rpc ".wth eval $CHAR C_ChatInfo.SendAddonMessage('WTHQ','999'..string.char(9)..'eval'..string.char(9)..'return 1','WHISPER',UnitName('player'))" >/dev/null
sleep 3
$O wait --grep 'WTH dropped client-originated WTHQ' --timeout 10 >/dev/null 2>&1 && W=1 || W=0
N=$($O logs --grep 'WTH reply req=999 ' --match tail --lines 5 2>&1 | grep -ac 'WTH reply req=999 ')
[ "$W" = 1 ] && [ "${N:-0}" = 0 ] && pass 7 "dropped-WTHQ warning logged, no reply req=999" || fail 7 "warn=$W replies999=${N:-?}"
# 8 unissued-id reply: the client sends a WTHR for an id the server never issued
rpc ".wth eval $CHAR C_ChatInfo.SendAddonMessage('WTHR','4242'..string.char(9)..'1/1'..string.char(9)..'1{}','WHISPER',UnitName('player'))" >/dev/null
sleep 3
$O wait --grep 'WTH dropped reply req=4242' --timeout 10 >/dev/null 2>&1 && W=1 || W=0
N=$($O logs --grep 'WTH reply req=4242 ' --match tail --lines 5 2>&1 | grep -ac 'WTH reply req=4242 ')
[ "$W" = 1 ] && [ "${N:-0}" = 0 ] && pass 8 "unissued-id warning logged, no reply req=4242" || fail 8 "warn=$W replies4242=${N:-?}"

# 9 secure fixed verbs
rpc ".wth do $CHAR cleartarget" && chk 'ok==1 and j["secure"] is True and j["exists"] is False' && pass 9a "req=$REQ $REPLY" || fail 9a "req=${REQ:-?} $REPLY"
rpc ".wth get $CHAR target" && chk 'ok==1 and j["exists"] is False' && pass 9b "req=$REQ $REPLY" || fail 9b "req=${REQ:-?} $REPLY"
rpc ".wth do $CHAR target $CHAR" && chk "ok==1 and j['secure'] is True and j['exists'] and j['isSelf']" && pass 9c "req=$REQ $REPLY" || fail 9c "req=${REQ:-?} $REPLY"
rpc ".wth get $CHAR target" && chk "ok==1 and j['name']=='$CHAR'" && pass 9d "req=$REQ $REPLY" || fail 9d "req=${REQ:-?} $REPLY"
# 10 issecure: seval is a negative finding - dynamic code (loadstring) taints, so seval reports false like eval
rpc ".wth eval $CHAR return issecure()" && chk 'ok==1 and j["results"]==[False]' && pass 10a "eval: req=$REQ $REPLY" || fail 10a "req=${REQ:-?} $REPLY"
rpc ".wth seval $CHAR return issecure()" && chk 'ok==1 and j["results"]==[False] and j["secure"] is False' && pass 10b "seval (MEASURED false: loadstring taints): req=$REQ $REPLY" || fail 10b "req=${REQ:-?} $REPLY"
# 11 secret arithmetic: fails in both (seval cannot be secure); the number is available from the fixed `get target`
rpc ".wth eval $CHAR return UnitHealth('player')+0" && chk 'ok==0 and "secret" in j["err"]' && pass 11a "eval: req=$REQ $REPLY" || fail 11a "req=${REQ:-?} $REPLY"
rpc ".wth seval $CHAR return UnitHealth('player')+0" && chk 'ok==0 and "secret" in j["err"]' && pass 11b "seval (MEASURED fails like eval): req=$REQ $REPLY" || fail 11b "req=${REQ:-?} $REPLY"
# 12 client-originated WTHS
rpc ".wth eval $CHAR C_ChatInfo.SendAddonMessage('WTHS','998'..string.char(9)..'cleartarget'..string.char(9),'WHISPER',UnitName('player'))" >/dev/null
sleep 3
$O wait --grep 'WTH dropped client-originated WTHQ.*998' --timeout 10 >/dev/null 2>&1 && W=1 || W=0
N=$($O logs --grep 'WTH reply req=998 ' --match tail --lines 5 2>&1 | grep -ac 'WTH reply req=998 ')
[ "$W" = 1 ] && [ "${N:-0}" = 0 ] && pass 12 "dropped-WTHS warning logged, no reply req=998" || fail 12 "warn=$W replies998=${N:-?}"
# 13 (run with RELAUNCH=1): relaunch WITHOUT --mods; seval/do must refuse
if [ "${RELAUNCH:-0}" = 1 ]; then
  ./client.sh $S launch >/dev/null 2>&1; ./client.sh $S enter-world >/dev/null 2>&1
  out=$($O console ".wth seval $CHAR return 1" 2>&1); out2=$($O console ".wth do $CHAR cleartarget" 2>&1)
  echo "$out | $out2" | grep -q 'secure carrier not loaded' && pass 13a "$out | $out2" || fail 13a "$out | $out2"
  rpc ".wth eval $CHAR return WTH_SECURE ~= nil" && chk 'ok==1 and j["results"]==[False]' && pass 13b "carrier block not loaded: req=$REQ $REPLY" || fail 13b "req=${REQ:-?} $REPLY"
fi
exit $FAIL
