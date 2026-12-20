# i1903bu: chained gather stands from the dungeon guide, the first gather as one chain (item 1903)

Base: `slice/i1903bt` 253a6b69bf3. Staging: `den-key24.stage` / `den-key2.stage` (copies of `../i1903bt/`), fresh bot
names per copy (`--suffix`, one letter, never reused in this slice's database), no GM command.

Readers: `stand_table.py DB RUN CHAIN SUFFIX...` (i1903bt's with the chain as an argument and the tag/stand rows);
`ref_party_pos.py A B` (the reference players' positions per second and casts); `gather-stands.md` (the per-gather reading
of the reference log and both videos).

| wave | run_id | build | +24 parties | +2 |
|---|---|---|---|---|
| 1 | 3 | 28807e756df (stand lines, tags by body pull, members to a party stand once it is clear) | a-j | k |
| 2 | 5 | 4a30df8856f (+ members come to the party stand at the puller's walk back; an attacked tagger hands the rest back) | l-s | t |

## Changes

1. Guide grammar (root patch `root-guide.patch`, compiled into `sql/updates/characters/master/2026_12_20_06_characters_bot_dungeon_guide_den_chain_stand.sql`):
   `stand chain N party X Y Z [tag SPAWN[,SPAWN...]] | comment` and `stand chain N tank | comment` -> table
   `bot_dungeon_chain_stand` (map_id, chain, kind 1 party / 2 tank, x, y, z, tags). Checks: the chain is a `pull` line of
   the guide, each tag spawn is a spawn of that pull, one line per chain.
2. `BotDungeonMgr::LoadChainStands` / `ChainStandOf` (loaded with the pull chains); `Run.Chain.StandKind/StandPos/Tags/Tagger`.
3. `BotPullApproachOrders::Advance` at the last leg: `tank` -> i1903bt's stand at the puller (`ChainStandAt`); `party` ->
   the puller walks the pack to the stand (the regroup leg); no line -> back to the members' trail wait point (the
   pre-i1903bt behaviour, `Collapse` when already within 8 yd). The `stand` row is now written by `Collapse` for every kind
   (`kind` = party / tank / wait).
4. Party stand members (`ChainPartyWait`, `ChainWaitOf`, `GatherWait`): they wait at the stop point and come to the stand
   when the puller starts its walk back (wave 1 sent them once the stand was clear: 3.5-6 s into the gather, where they
   fought the Earthwhisper Tenders without the tank; c's Arms died at 9.4 s).
5. Tags (`ChainTagStep`, `ChainTagging`, `UpdateChainGatherAssist`): the damage dealer nearest the first tag spawn walks into
   each tag pack (a body pull) and then to the stand, the assist leaves it alone until it is within 6 yd of the stand; the
   puller's legs leave the tag creatures out. Once attacked it walks into no further pack and hands the rest back to the
   puller's last legs (`tag_handback`; wave 1: the Outlaw died walking into route pull 4 with route pull 1 at its heels in a,
   b, e).
6. Den guide: `pull 12` = the 17 spawns of route pulls 1-8 (the old line held only route pull 1 on the route: `MakePlan`
   added nothing, `nothing_to_gather` 9 of 9 in i1903bt wave 2, so route pulls 1-8 were pulled one by one); `stand chain 12
   party 4303 -5033 100.3 tag` route pulls 1 and 4; `stand chain 21|51|61|81 tank`.
7. Not built: the healer's Capacitor Totem on the arriving pack. The reference log has no Capacitor Totem in the first
   gather: its only cast before 900 s is at 623.75 s in the valley walk; at the first stand the Shaman casts Wind Rush Totem
   28.5 s (on its way in), Stormstream Totem 32.2 s, Bloodlust 34.3 s, Surging Totem 38.5 s (`gather-stands.md`).

## Check: the first gather (`wave1-gather1.txt`, `wave2-gather1.txt`, `wave2-gather1-lust.txt`)

| | gather s (begin -> stand) | swings on the tank in the gather (landed) | tank hp at stand | arrival spread s (first, median, last) | tank after stand | deaths (party, 60 s) | lust after stand |
|---|---|---|---|---|---|---|---|
| reference | ~15 (leaves the arrival 16 s, first Provoke 20.6, stand 31) | 4 (24.5-29.3 s) | survives the fight | 0-7.7 (30.1-37.8 s) | survives | 0 | 3.3 s (34.3 s) |
| wave 1 (+24, 2 of 10 at the stand) | d 20.7, j 25.9 | 3-164 (36-164 in the 8 that wiped first) | 93%, 87% | d 0.6/2.8/4.4, j 0.0/1.9/13.2 | dies 5.6, 13.8 s | 5-18 per party, all 10 wipe | - |
| wave 2 (+24, 6 of 8 at the stand) | 18.6-26.4 (median 20.5) | 8-12 (median 10; 2-6 landed) | 45, 57, 92, 61, 55, 56% (median 56) | first 0.3-3.5, median 1.4-11.0, last 3.8-12.6 | l 7.5, m 3.8, p 9.2, q 17.6, s 34.7 s; r alive | l 6, m 7, p 5, q 8, r 1, s 4; n, o wipe before the stand | l 5.5, p 8.3, q 11.1, m 44, r 54, s 34 s |
| wave 2 +2 (t) | 29.4 | 23 (13) | 100% | 1.4/6.7/14.9 | alive | 0 | 3.8 s |

The tagger (Outlaw in l, n, p, q, r, t; Arms in m, s; Feral in o) tags route pull 1 by 11.3-11.8 s and hands route pull 4
back at 12-15.6 s at 25-54% health (+24).

## Check: route pull 10 (chain 21, `stand chain 21 tank`)

No +24 party of either wave reached route pull 10: after the first gather's wipe the parties fight the leftover gathered
creatures by the dream arrival (party l: `gave_up engaged_elsewhere` on the Spirit of Hunger at 445 s, Starvation Effigies
on the members, `sync alive_again` repeated). The +2 regression party t: route pull 10 at 115 s (i1903bt r: 143 s, route
pulls 1-8 one by one), gather 31.8 s, 8 swings (6 landed), tank 83% at the stand, arrival 1.4/8.1/14.1 s, alive, 0 deaths.
The Hoardmonger (t): pulled 435 s, kill 33.8 s (i1903bt r: 477 s, 34.8 s; i1903bp 499-574 s).

## Open

- The +24 first gather (17 creatures, one stand) wipes 7 of 8 parties in wave 2: the tank dies 3.8-17.6 s after the stand
  in 4 of 6 (s at 34.7 s, r alive), as at route pull 10 in i1903bt (7.8 s median). The reference tank takes 4 swings in the gather and
  the party lusts 3 s after the stand; the bots' lust lands 5.5-54 s after it (it qualifies only when a member fights a
  route pull 7 creature: the Spirit of Hunger reaches the members at the stand).
- The tag is a body pull: the reference Outlaw tags with Pistol Shot from range (20.8, 25.8 s), Sprints and Feints; the bots'
  tagger loses 46-75% of its health on route pull 1 and route pull 4 goes back to the tank.
- Wipe recovery against a gathered pack left by the dream arrival stalls the +24 runs (above).
