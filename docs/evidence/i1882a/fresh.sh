#!/bin/bash
# fresh.sh <dbname> <sql dir> : build a characters DB from the base SQL + the updater in the slice's db container
set -euo pipefail
db="$1"; sqldir="$2"; tag="${3:-73e9d6581b5c}"
c=wow-i1882a-db
docker exec $c sh -c "mysql -uroot -p\"\$MYSQL_ROOT_PASSWORD\" -e \"DROP DATABASE IF EXISTS \\\`$db\\\`; CREATE DATABASE \\\`$db\\\` DEFAULT CHARSET utf8mb4 COLLATE utf8mb4_unicode_ci; GRANT ALL PRIVILEGES ON \\\`$db\\\`.* TO 'trinity'@'%';\"" 2>&1 | grep -v Warning || true
conf=/tmp/i1882/conf-$db; rm -rf $conf; cp -r /tmp/i1882/conf $conf
sed -i -E "s#^(Login|World|Hotfix)DatabaseInfo( *)= \"db;#\1DatabaseInfo\2= \"127.0.0.1;#; s#^CharacterDatabaseInfo.*#CharacterDatabaseInfo = \"127.0.0.1;3306;trinity;trinity;$db\"#; s#^Updates.EnableDatabases.*#Updates.EnableDatabases = 2#" $conf/worldserver.conf
logs=/tmp/i1882/logs-$db; rm -rf $logs; mkdir -p $logs; chmod 777 $logs
t0=$(date +%s%N)
docker run --rm --network container:$c --entrypoint worldserver \
  -v $conf:/configs:ro -v $logs:/logs -v $sqldir:/home/circleci/project/sql:ro \
  -v /home/accoleon/wowmidnight/local_sql_fixes/characters:/home/circleci/project/sql/custom/characters:ro \
  trinitycore/trinitycore:$tag --update-databases-only -c /configs/worldserver.conf --config-dir /configs/bots.d > $logs/stdout.txt 2> $logs/stderr.txt || echo "exit $?"
t1=$(date +%s%N)
echo "elapsed $(( (t1 - t0) / 1000000 )) ms"
tail -3 $logs/stdout.txt; echo "stderr:"; tail -5 $logs/stderr.txt
