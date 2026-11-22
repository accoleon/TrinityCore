# $1 = label, $2 = go args
S=slice-i1160c; O=tools/observe/observe
./client.sh $S type ".go xyz $2" >/dev/null; $O $S wait --for 4 >/dev/null
$O $S console saveall >/dev/null; echo "$1 start: $($O $S db "SELECT CONCAT_WS(' ',ROUND(position_x,2),ROUND(position_y,2),ROUND(position_z,2),ROUND(orientation,2)) FROM characters WHERE name='Rayna'" | tail -1)"
./client.sh $S key Num_Lock >/dev/null; $O $S wait --for ${3:-4} >/dev/null; ./client.sh $S shot --name "$1" 2>&1 | tail -1 | cut -d' ' -f1; ./client.sh $S key Num_Lock >/dev/null; $O $S wait --for 2 >/dev/null
$O $S console saveall >/dev/null; echo "$1 end: $($O $S db "SELECT CONCAT_WS(' ',ROUND(position_x,2),ROUND(position_y,2),ROUND(position_z,2),ROUND(orientation,2)) FROM characters WHERE name='Rayna'" | tail -1)"
