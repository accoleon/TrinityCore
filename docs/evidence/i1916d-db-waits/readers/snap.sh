#!/bin/bash
# snap.sh save|restore : the slice's own database directory, copied by reflink while its containers are stopped
set -e
S=/home/accoleon/wowmidnight-runtime/stacks/active/i1916d
docker stop -t 180 wow-i1916d-worldserver >/dev/null 2>&1 || true; docker stop -t 120 wow-i1916d-db >/dev/null
case $1 in
 save) docker run --rm --network none -v $S:/s --entrypoint bash mysql:8.4 -c 'test ! -e /s/mysql.start && cp -a --reflink=always /s/mysql /s/mysql.start';;
 restore) docker run --rm --network none -v $S:/s --entrypoint bash mysql:8.4 -c 'test -d /s/mysql.start && find /s/mysql -mindepth 1 -delete && cp -a --reflink=always /s/mysql.start/. /s/mysql/';;
esac
echo "$1 done"
