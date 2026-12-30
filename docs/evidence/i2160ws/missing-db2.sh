#!/bin/bash
# missing-db2.sh: boots both binaries with a DataDir that lacks two DB2 files and keeps the end of their output
E=/home/accoleon/wowmidnight-runtime/evidence/i2160ws; W=/home/accoleon/wowmidnight/stacks/active/i2160ws; C=wow-i2160ws-worldserver; O=$E/failure; mkdir -p $O
docker exec $C sh -c 'rm -rf /logs/data; mkdir -p /logs/data/dbc/enUS; for d in /trinity/data/*; do [ $(basename $d) = dbc ] || ln -s $d /logs/data/; done; for f in /trinity/data/dbc/*; do [ $(basename $f) = enUS ] || ln -s $f /logs/data/dbc/; done; for f in /trinity/data/dbc/enUS/*; do case $f in */BroadcastText.db2|*/SpellName.db2) ;; *) ln -s $f /logs/data/dbc/enUS/;; esac; done; ls /logs/data/dbc/enUS | wc -l; ls /trinity/data/dbc/enUS | wc -l'
cp $W/configs/worldserver.conf $O/worldserver.conf.kept; sed -i 's#^DataDir = .*#DataDir = "/logs/data"#' $W/configs/worldserver.conf
for v in before after; do
  docker stop -t 60 $C >/dev/null; rm -f $W/server/bin/worldserver; cp $E/worldserver.$v $W/server/bin/worldserver; docker update --restart=no $C >/dev/null; T=$(date -u +%FT%TZ); docker start $C >/dev/null
  echo "$v exit $(timeout 55 docker wait $C)"; docker logs --since $T $C 2>&1 | tail -6 | tee $O/missing-db2.$v.txt
done
cp $O/worldserver.conf.kept $W/configs/worldserver.conf; docker update --restart=always $C >/dev/null
