#!/bin/bash
# sums.sh <db> : per table "name checksum rows create_md5" for every table in the DB
db="$1"
docker exec wow-i1882a-db sh -c "mysql -uroot -p\"\$MYSQL_ROOT_PASSWORD\" -N -B $db -e 'SHOW TABLES'" 2>/dev/null | while read t; do
  cs=$(docker exec wow-i1882a-db sh -c "mysql -uroot -p\"\$MYSQL_ROOT_PASSWORD\" -N -B $db -e 'CHECKSUM TABLE \`$t\`'" 2>/dev/null | awk '{print $2}')
  cr=$(docker exec wow-i1882a-db sh -c "mysql -uroot -p\"\$MYSQL_ROOT_PASSWORD\" -N -B $db -e 'SHOW CREATE TABLE \`$t\`'" 2>/dev/null | sed -E 's/ AUTO_INCREMENT=[0-9]+//' | md5sum | cut -c1-12)
  echo "$t $cs $cr"
done
