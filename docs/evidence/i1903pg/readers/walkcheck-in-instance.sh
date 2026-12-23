cd /home/accoleon/wowmidnight
i=0
while IFS='|' read -r n l; do
  if (( i++ % 12 == 0 )); then tools/observe/observe i1903pg console 'bots teleport Viadokpg 4999 -4852 -23.4 2825' >/dev/null; tools/observe/observe i1903pg wait --console 'bots position Viadokpg' --grep 'map 2825, orient' --timeout 60 >/dev/null || { echo "TELEPORT FAILED"; exit 1; }; fi
  echo "## $n"; tools/observe/observe i1903pg console "$l"
done
