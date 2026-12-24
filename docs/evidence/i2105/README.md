# item 2105: quest item sources of the Midnight zone guides

Final build 8396b5e21f29, slice i2105, `final.stage` (one bot per quest, staged 16:47 PST at its first new source; read after 10 minutes). `sources.tsv` lists every objective with its spawns and why one has none.

```
Migaax 88987 {238964: '6/6'} turned_in   
Migabx 87256 {235912: '15/15'} turned_in   
Migacx 89503 {239447: '30/30'} turned_in   
Migadx 93180 {}    
Migaex 91288 {246153: '8/8'} turned_in   
Migafx 90467 {240484: '6/6'} turned_in   
Migagx 91586 {246926: '6/6'} turned_in   
Migahx 91359 {246886: '6/6'} turned_in   
Migaix 90468 {240485: '8/8'} turned_in   
Migajx 91558 {251902: '10/10'} turned_in   
Migakx 91559 {251905: '6/6'} turned_in  deaths1 
Migalx 92604 {256692: '50/50'} turned_in   
Migamx 92605 {256694: '8/8'} turned_in   
Miganx 91963 {249387: '10/15'}    
Migaox 93259 {259471: '10/10'} turned_in   
Migapx 93093 {256672: '35/35'} turned_in   
```

- 93180: the boars die and give no Thorncap (265341), untraced.
- 91963: 10 of 15 when read; an earlier build's bot turned it in (`sample3.stage`).
- 91348 needs its wyrm event (247392); 92883 credits its four items and then waits for 255260 and the hunt credits; 91070 and 91376: a source stands where the bot's walk ends (hop_failed).
- 93432 has no source: its item list names Harrison Jones and Prigmon in a town.

## Clickable objects

`objects.tsv` lists the objects placed per objective. Wave 1 (`objects.stage`, one bot per quest at the object):
```
Mjgaax 86513 {238534: '4/4', 504769: '1/4'}    | objective_no_credit objective total 5 after 180000 ms in place
Mjgabx 86643 {240659: '1/1', 251873: '2/4', 251838: '2/2'}  skip1  | objective_no_credit objective total 5 after 30000 ms in place (objective 464905 (creature 251873) 2/4, last credit 42 s ago)
Mjgacx 86681 {245723: '1/1', 249283: '3/3'} turned_in skip2  
Mjgadx 86721 {253333: '4/4', 253334: '1/1'} turned_in   
Mjgaex 87267 {516295: '1/1', 237956: '1/1', 246210: '1/1'} turned_in   
Mjgafx 87391 {}    | objective_no_credit objective total 0 after 180000 ms in place
Mjgagx 87394 {242070: '1/1', 242071: '1/1', 242072: '1/1', 242073: '1/1'} turned_in skip1  
Mjgahx 87400 {240628: '3/3'} turned_in skip1  
Mjgaix 88988 {239138: '1/1'}    | objective_no_credit objective total 1 after 180000 ms in place
Mjgajx 89034 {525659: '6/6'} turned_in   
Mjgakx 89199 {239511: '1/1', 242051: '1/4'}    | hop_failed from map 0 (9144, -4865, 98) to map 0 (9144, -4865): walk hop 1/1 'walk' to (9144, -4865, 57) made no progress
Mjgalx 89205 {531507: '1/1', 242999: '1/1', 243002: '1/1', 243003: '1/1', 242253: '1/1'} turned_in skip3  
Mjgamx 89206 {}    | objective_no_credit objective total 0 after 180000 ms in place
Mjganx 89560 {619406: '1/1', 619349: '1/6'}    | objective_no_credit objective total 3 after 180000 ms in place
Mjgaox 90485 {251075: '1/1', 251272: '1/1', 241615: '1/1', 242824: '1/1', 241614: '1/1'} turned_in   
Mjgapx 90534 {242693: '1/1', 242699: '1/1', 242935: '1/1'} turned_in skip2  
Mjgaqx 90535 {255779: '1/1', 242698: '1/1'} turned_in skip1  
Mjgarx 90782 {537190: '1/1'} objectives_done   
Mjgasx 90872 {}    | objective_no_credit objective total 0 after 180000 ms in place
Mjgatx 90875 {}    | objective_no_credit objective total 0 after 180000 ms in place
Mjgaux 91292 {245256: '4/4'} turned_in   
Mjgavx 91380 {556497: '1/1', 556499: '1/1', 248259: '1/1', 248507: '1/1', 248494: '1/1', 248465: '1/1'} turned_in skip4  
Mjgawx 91406 {555777: '1/1', 555775: '1/1'}    | objective_no_credit objective total 2 after 180000 ms in place
Mjgaxx 91409 {555818: '1/1', 555817: '1/1'} turned_in   
Mjgayx 91412 {}    | objective_no_credit objective total 0 after 180000 ms in place
Mjgazx 91494 {247951: '1/1'}    | objective_unhandled objective total 1 after 30000 ms in place
Mjgbax 91544 {567738: '1/1', 556498: '1/1', 567396: '1/1', 567397: '1/1', 567398: '1/1'} turned_in   
Mjgbbx 91546 {}    | objective_no_credit objective total 0 after 180000 ms in place
Mjgbcx 91551 {556532: '3/5'}    | objective_no_credit objective total 3 after 180000 ms in place
Mjgbdx 91556 {548725: '1/1', 556534: '1/1'} turned_in   
Mjgbex 91560 {605196: '1/1', 605198: '1/1'}    | no_drop_source nothing in this world loots item 253518: item 253518 has no drop source in creature_loot_template or a gameobj
Mjgbfx 91588 {558065: '1/1', 558066: '1/1', 558059: '1/1'} turned_in   
Mjgbgx 91589 {565800: '1/1', 558135: '1/1', 558126: '1/1', 558129: '1/1', 558146: '1/1'} turned_in   
Mjgbhx 91748 {248947: '1/4', 563605: '1/1'}    | objective_no_credit objective total 2 after 180000 ms in place (objective 463650 (creature 248947) 1/4, last credit 199 s ago)
Mjgbix 91876 {576255: '11/12'}    | objective_no_credit objective total 23 after 180000 ms in place
Mjgbjx 91886 {566549: '1/1', 570514: '1/1', 570515: '1/1'} turned_in   
Mjgbkx 92155 {570643: '1/1', 571058: '1/1', 571056: '1/1'} turned_in   
Mjgblx 92157 {570645: '1/1', 250890: '1/3'}    | objective_no_credit objective total 2 after 30000 ms in place (objective 464392 (creature 250890) 1/3, last credit 30 s ago)
Mjgbmx 92396 {250807: '1/1'}    
Mjgbnx 92510 {}    
Mjgbox 92511 {}    
Mjgbpx 92662 {252740: '4/4', 252741: '1/1'}  skip2  | no_drop_source nothing in this world loots item 260590: item 260590 has no drop source in creature_loot_template or a gameobj
Mjgbqx 92864 {584495: '4/5'}    | objective_no_credit objective total 4 after 180000 ms in place
Mjgbrx 93095 {588950: '1/1', 254253: '1/1'} turned_in   
Mjgbtx 93181 {}    | objective_no_credit objective total 0 after 180000 ms in place
Mjgbux 93258 {612363: '1/1', 257402: '1/1', 257488: '1/1'} turned_in skip2  
Mjgbvx 93436 {254852: '3/3', 254890: '7/7', 254853: '1/1'} turned_in skip1  
Mjgbwx 93734 {}    | objective_no_credit objective total 0 after 180000 ms in place
```
Wave 2 (`objects2.stage`, the failures from the quest's first step, 91e9228f5cbf):
```
Mkgaax 86513 {238534: '4/4', 504769: '1/4'}    | objective_no_credit objective total 5 after 180000 ms in place
Mkgabx 86643 {240659: '1/1', 251873: '2/4', 251838: '2/2'}  skip1  | objective_no_credit objective total 5 after 30000 ms in place (objective 464905 (creature 251873) 2/4, last credit 41 s ago)
Mkgacx 87391 {235632: '30/30', 526025: '1/1'} turned_in   
Mkgadx 88988 {239138: '1/1'}    | objective_no_credit objective total 1 after 180000 ms in place
Mkgaex 89206 {243009: '1/1', 527392: '6/6'} turned_in skip1  
Mkgafx 89560 {619406: '1/1', 619349: '1/6'}    | objective_no_credit objective total 3 after 180000 ms in place
Mkgagx 90872 {241626: '8/8', 541696: '1/1'} turned_in skip1  
Mkgahx 90875 {244435: '1/1', 37969: '1/0', 544373: '1/1', 246061: '1/1'} turned_in skip1  
Mkgaix 91406 {555777: '1/1', 555775: '1/1'}    | objective_no_credit objective total 2 after 180000 ms in place
Mkgajx 91412 {248087: '1/1', 555816: '1/1'} turned_in skip1  
Mkgakx 91494 {247951: '1/1'}    | objective_unhandled objective total 1 after 30000 ms in place
Mkgalx 91546 {}    | no_route from map 0 (8131, -4218) to map 2771 (930, -503) for guide 'Leveling Guides\Midnight (80-90)\Full Zones (Story
Mkgamx 91551 {556532: '5/5'} turned_in   
Mkganx 91748 {248947: '1/4', 563605: '1/1'}    | objective_no_credit objective total 2 after 180000 ms in place (objective 463650 (creature 248947) 1/4, last credit 199 s ago)
Mkgaox 91876 {576255: '12/12'} turned_in   
Mkgapx 92157 {570645: '1/1', 250890: '1/3'}    | objective_no_credit objective total 2 after 30000 ms in place (objective 464392 (creature 250890) 1/3, last credit 30 s ago)
Mkgaqx 92396 {250807: '1/1'}    
Mkgarx 92510 {}    
Mkgasx 92511 {}    
Mkgatx 92864 {584495: '4/5'}    | objective_no_credit objective total 4 after 180000 ms in place
Mkgaux 93181 {}    | objective_no_credit objective total 0 after 30000 ms in place
Mkgavx 93734 {}    | objective_no_credit objective total 0 after 180000 ms in place
```

## Floors and faction

`floors.stage` on 82a6786a1167, one bot per quest, read after 10 minutes:
```
Mogaax 91376 {247243: '7/10'}    
Mogabx 91359 {246886: '6/6'} turned_in   
Mogacx 91363 {246372: '10/10'}    
Mogadx 87256 {235912: '15/15'} turned_in   
Mogaex 90827 {243598: '8/8'} turned_in   
Mogafx 90485 {251075: '1/1', 241615: '1/1', 251272: '1/1', 242824: '1/1', 241614: '1/1'} turned_in   
Mogagx 90569 {242226: '6/6'} turned_in   
Mogahx 89334 {239083: '1/1', 243189: '1/1', 243188: '1/1'} turned_in   
Mogaix 89506 {241998: '2/2', 239480: '3/3'} turned_in   
Mogajx 92939 {260363: '5/6'}    
Mogalx 93093 {256672: '35/35'} turned_in   
Mogamx 91558 {251902: '10/10'} turned_in  deaths2 
Moganx 92604 {256692: '50/50'} turned_in   
Mogaox 88987 {238964: '6/6'} turned_in   
Drumone 42622 {138198: '2/4', 138199: '2/4'}   deaths4 
```
