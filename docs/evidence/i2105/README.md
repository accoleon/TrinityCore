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

## Kill targets (kills.stage)

Slice i2105d, build ba75d262e0db: 57 bots, one per quest, about ten minutes. 40 turned in; the others stopped where shown.
`nospawn` lines are quests the stage left out. Six creatures moved to the file that owns their row after this run (same faction).

```
Kilaax 86514 {235708: '1/1', 238779: '1/1', 238342: '1/1'} turned_in skip1  
Kilabx 86542 {523866: '1/1', 36806: '1/0', 236923: '15/15'}    
Kilacx 86557 {239684: '12/12'} turned_in   
Kiladx 86562 {243142: '1/1', 243141: '1/1', 243140: '1/1'} turned_in  deaths1 
Kilaex 86565 {243730: '1/1', 235570: '1/1', 243789: '1/1'} objectives_done skip3 deaths1 
Kilafx 86658 {245442: '1/1'}    | objective_no_credit objective total 1 after 240000 ms in place
Kilagx 86664 {245352: '1/1', 245365: '1/1', 526964: '1/1'} turned_in skip1  
Kilahx 86877 {237582: '4/4'} turned_in   
Kilaix 86897 {241386: '1/1'} turned_in   
Kilajx 86942 {237654: '1/1', 237737: '1/1', 240388: '1/1', 240389: '1/1'} turned_in skip1  
Kilakx 88768 {239808: '1/1'}    | step_timeout interaction budget of 240000 ms spent at step 228 (kill); guide point (-109, 620) is 3 yd away
Kilalx 88986 {241248: '8/8'} turned_in   
Kilamx 88989 {241612: '1/1', 240530: '1/1'} turned_in   
Kilapx 90484 {242397: '1/1', 250528: '1/1'} turned_in skip1  
Kilaqx 90602 {242765: '1/1'}    | no_drop_source nothing in this world loots item 246117: item 246117 is listed in creature_questitem on Gomphusta (242765) (th
Kilarx 90622 {252783: '1/1', 252770: '5/5'} turned_in skip1  
Kilasx 90851 {255323: '12/12'} turned_in   
Kilatx 90860 {244661: '1/1'} turned_in   
Kilaux 90918 {244935: '1/1', 244936: '1/1', 244937: '1/1'} turned_in   
Kilavx 90919 {244939: '1/1'} turned_in   
Kilawx 91071 {245676: '1/1'} turned_in   
Kilaxx 91086 {237655: '1/1'}    | objective_no_credit objective total 1 after 240000 ms in place
Kilayx 91147 {253405: '6/6', 5703: '1/1'} turned_in   
Kilazx 91149 {256135: '1/1'}    | objective_no_credit objective total 1 after 180000 ms in place
Kilbax 91343 {251728: '1/1'} objectives_done   
Kilbbx 91361 {256992: '8/8'} turned_in   
Kilbcx 91378 {248089: '15/15'} turned_in  deaths3 
Kilbdx 91381 {246892: '1/1'}  skip2 deaths3 | step_kills_bot died 3 time(s) at this step (kill), no progress
Kilbex 91382 {248527: '1/1', 247559: '1/1', 248544: '1/1'} turned_in skip1  
Kilbfx 91404 {236561: '1/1', 246681: '1/1'} objectives_done   
Kilbgx 91537 {248642: '1/1', 241627: '1/1'} turned_in skip2  
Kilbhx 91545 {249378: '1/1', 247625: '1/1'} turned_in   
Kilbix 91552 {247772: '8/8'} turned_in   
Kilbjx 91553 {247665: '1/1'} turned_in   
Kilbkx 91561 {247672: '1/1'} turned_in   
Kilblx 91749 {248349: '1/1', 248659: '1/1'} turned_in   
Kilbmx 91750 {248350: '1/1'} turned_in   
Kilbnx 91887 {248920: '1/1'} turned_in   
Kilbox 92156 {250843: '8/8'} turned_in   
Kilbpx 92157 {250885: '1/1', 250890: '1/3'}    | objective_no_credit objective total 2 after 30000 ms in place (objective 464392 (creature 250890) 1/3, last credit 30 s ago)
Kilbqx 92159 {39508: '1/0', 248812: '1/1'} turned_in   
Kilbrx 92164 {256769: '15/15'} turned_in   
Kilbsx 92495 {251687: '7/7', 251688: '7/7', 251693: '3/3'} turned_in   
Kilbtx 92496 {251698: '1/1'} turned_in   
Kilbux 92508 {}    
Kilbvx 92512 {}    
Kilbwx 92607 {}    | objective_no_credit objective total 0 after 30000 ms in place
Kilbxx 92616 {246162: '4/6'} turned_in   
Kilbyx 92617 {254226: '4/4'} turned_in   
Kilbzx 92661 {248872: '1/1'}    | objective_no_credit objective total 1 after 240000 ms in place
Kilcax 92737 {198029: '12/12'} turned_in  deaths1 
Kilcbx 92739 {253558: '1/1'} objectives_done   
Kilccx 92864 {253317: '8/8', 584495: '5/5'} turned_in   
Kilcdx 92885 {254495: '1/1', 253400: '1/1'} turned_in   
Kilcex 92948 {256403: '1/1'}  skip2  | hop_failed from map 2771 (1881, 633, -184) to map 2771 (1869, 770): walk hop 1/1 'walk' to (1869, 770, -223) made no prog
Kilcfx 93095 {254253: '1/1'} turned_in   
Kilcgx 93180 {257953: '1/1', 258013: '1/1', 257946: '6/6', 257945: '4/4', 265341: '20/20'} turned_in skip2  
```

## Swamp water (swamp.stage)

Slice i2105e, build aedc42413deb. Bots in LiquidType 952 (Harandar) and 1225 (Zul'Aman): no environmental damage. Quest 91381
turned in without a death (three deaths in lava before). Control in LiquidType 7 (Slow Magma): 32 lava ticks, 3 deaths. The
navmesh tiles report their former magma polygons as water (`magma polys that are water N` in Server.log).

## Vendor items behind talk steps, and floors under a sky shell (vendors.stage)

Slice i2105f, about four minutes. Bought their item: 40520 (132247), 92023 (three items), 66223, 79714, 12649. Turned in: 92023,
66223, 94677. 94677 stopped before at a point resolved to the terrain under its floor (`rule single`, z 1284.43); it now resolves to
z 1290.05 (`rule quest-poi-floor`). Not fixed here: 79176 gets no credit, the vendor of 43514 refuses the sale (BuyResult 12).
