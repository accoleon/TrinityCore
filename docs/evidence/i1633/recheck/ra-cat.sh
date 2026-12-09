#!/usr/bin/env bash
# usage: ra-cat.sh <slice> <wait> "<line>": auth then send line + quit, cat the socket to EOF
set -u
slice=$1; wait=$2; line=$3
cred=$HOME/.config/wowmidnight/ra-credentials
u=$(sed -n 's/^\(WOW_\)\?RA_USER=//p' "$cred"); p=$(sed -n 's/^\(WOW_\)\?RA_PASS=//p' "$cred")
port=$(grep -E '^Ra.Port' /home/accoleon/wowmidnight/stacks/active/$slice/configs/worldserver.conf | sed 's/.*= *//')
{
printf 'WOW_RA_PORT=%q\nWOW_RA_USER=%q\nWOW_RA_PASS=%q\nWOW_RA_LINE=%q\n' "${port:-3443}" "$u" "$p" "$line"
cat <<'EOS'
exec 3<>/dev/tcp/127.0.0.1/$WOW_RA_PORT
rd(){ local b= c; while IFS= read -r -N1 -t 20 -u 3 c; do b+=$c; [[ $b == *"$1" ]] && return 0; done; return 1; }
rd "Username: "; printf '%s\r\n' "$WOW_RA_USER" >&3; rd "Password: "; printf '%s\r\n' "$WOW_RA_PASS" >&3; rd "TC>"
printf '%s\r\n' "$WOW_RA_LINE" >&3
tailb=
while :; do chunk=; IFS= read -r -N 200000 -t 5 -u 3 chunk; printf '%s' "$chunk"; [ -n "$chunk" ] && tailb=${chunk: -3}; [[ $tailb == "TC>" && -z $chunk ]] && break; done
EOS
} | timeout -k 2 $wait docker exec -i wow-$slice-worldserver bash -s
