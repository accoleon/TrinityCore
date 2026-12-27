.print Avatar presses: name, key s, s since smash, s to next smash, creatures struck by the warrior in 3 s, boss
select w.name,round(av.s),round((c0-sm)/1000.0,1),round((nsm-c0)/1000.0,1),(select count(distinct target) from damage_done d where d.guid=av.guid and d.t between c0 and c0+3000) from av join w on w.guid=av.guid order by 1,2;
