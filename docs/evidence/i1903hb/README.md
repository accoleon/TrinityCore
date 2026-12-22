# i1903hb: the draw of the +24 gathers, the members at the stand, Acid Rain in the draw (item 1903)

Offline on the recordings of i1903gy plus two +20 parties (`RAW-WINDOWS.md`); references are the stored +20 to +25 logs, the closest is 26582959 (+24 Brewmaster).
Seconds count from the `pull.chain` `begin` row. No +20 recording is in the assigned files; the +20 figures are the two single parties s1 (gx) and s2 (cg).

**No staged wave shows a shorter draw.** Their gathers hold 9 creatures and no tagger, for which the recorded pack order is already the shortest, and in the wave of the committed build only 4.
The members stay behind the puller in all four first gathers of that wave, on the small gather. The gain on a full gather is a replay figure until a full +24 party runs.

## Where the time goes (first gathers)

| | ours | 26582959 |
|---|---|---|
| first hits, south end | about 10.7 s | 9.5-10 s |
| after it | a loop to the west packs 522 and 513, about 7 s | turns back at once; the Outlaw shoots the west packs at 0, 4 and 6 s |
| turn back / stand (medians) | 18.1 s / 4.2 s later | 12 s after the first hit it stands |
| walked, stopped | 255 yd, 0.7 s | - |
| swings at the tank while it draws | 0.28 a second | 0.65 a second |

- **Cause a.** The plan gives five creatures (510, 513, 527, 506, 522) to the tagger, and a second loop puts them back into the tank's legs.
- **Cause b.** The tagger stands still 26.09 yd from spawn 11000510 until the 15 s limit (`tag_skip`): the range is measured in 3D, the walk's end in 2D, and 7.4 yd of height lie between. In the file another slice moves; not fixed here (below).
- **Cause c.** The packs go nearest first, which at +20 walks south, then west, then back.
- The tank is not hit more often than the reference, it draws longer. Median loss in the draw 60% of its health, 43% in the 5 s after the turn (21 gathers, `ls.py`).
- `SecureDrawn` rarely holds in the draw (1.5 s at most) and up to 4 s and more on the walk back.

**The server rules agree with retail** (`fr2.py`, `fr3.py`, `st.py`, `st2.py`): swings from behind are avoided 2-11% in the references and never on the server, from the front 32-59%;
Stagger takes the same share from behind (0.78 and 0.77 reference, 0.74 and 0.75 ours); nobody is dazed in either. No server rule was changed. Chase range and leash showed no difference that explains the draw, but were not measured on their own.

## Members at the stand before the puller

`PartyApproach` moved the wait point to the stand as the puller turned to the stand's own pack, wherever the puller was, and before that followed the puller's trail past the stand.
In 29 of 40 recorded gathers a member is within 12 yd of the stand before the puller (`members-first.txt`): median lead 2.2 to 3.3 s by member, longest 16.7 s; 9 arrivals were swung at, 3 members died there.
In six reference runs no damage dealer is there before the tank is within 11 yd; only the +24 Restoration shaman comes 3 s ahead. The others wait 20 yd off or farther (`rm.py`).

## Acid Rain in the draw

- Retail's Acid Rain does strike enemies outside the fight: in 24309606 it struck the Sentinel of Winter first and the boss swung at the shaman 1.65 s later. The server rule stays. Of about 2,150 creatures in 12 reference runs about 25 were first struck by it, nearly all of them summons.
- 15 recorded draws have Acid Rain hits: 6 with a Surging Totem of the last 26 s, 7 with a Healing Stream Totem or Chain Heal within 11 s and no Surging Totem, 2 with neither. For the 7 the source is taken from the timing (the class set's Healing Rain at the healed member); no row names it.
- The reference's first Healing Stream or Stormstream Totem of the first gather is the stand's (11.4 and 11.9 s). One second gather has it at 4.8 s.

## Changes

| commit | what |
|---|---|
| d8bb43f759f | the tagger's creatures do not come back into the puller's legs |
| c42d3d24a9d, test dc3a9dad776 | with a party stand the packs go in the order of the shortest walk that ends at it |
| 77038492972 | no `SecureDrawn` stop on the walk back (a carry gather keeps it) |
| 2216649ce2d | Restoration: Totemic Projection at the victim not during a draw; Healing Stream and Stormstream Totem wait unless a member is at 50% |
| 44a40ca2946 | members keep 20 yd off the stand while the puller draws, and take it once it is 10 yd nearer than the nearest of them |

**Land d8bb43f759f together with `tag-step-height.diff.txt`** (`BotPullChainOrders::TagStep` of slice/i1918g; the same block is in `BotDungeonMgr::ChainTagStep`). Without it nobody draws a creature the tagger gives up on: 11 of 16 fight.
The patch is neither compiled nor run.

## Replay

| replay | built on | judged on |
|---|---|---|
| turn back, first gathers with a tagger (`replay-draw.txt`) | p5 and checks, 9: 17.9 to 9.9 s | p50 and p6, 11: 19.0 to 10.7 s |
| at the stand | 22.1 to 15.7 s | 23.8 to 17.1 s |
| health lost by the stand | 132 to 86% | 115 to 71% |
| lead of the first member, first gathers (`replay-members.txt`) | 11: median 2.2 to 0 s, 2 s and more 6 to 0 | 16: 3.1 to 0 s, 9 to 0 |

- The draw replay cuts the recorded gather at the end of the puller's own legs and walks it back at 7.2 yd a second. It assumes that the tagger draws its packs, so it needs the patch above; it does not replay the fight.
- The member replay moves the members at 8 yd a second by the rule itself: it shows how often the rule applies more than what comes of it. Two forms of the rule passed a replay and failed in the server: the trail point within 12 yd of the stand, and the release at the turn back.
- Walked yards by order alone (`replay-order.txt`, straight lines): first gathers of 16 367 to 258, the +20 ones 406 to 341, the staged 9-creature gather unchanged at 284.
- The `SecureDrawn` and Restoration changes were not replayed.

## Staged waves: four +24 parties each, from the key into the first stand (`check-gathers.txt`)

One wave per build; the members' rule changed between them. `n1` is i1903gy's.

| wave | build | first gather | first member ahead of the puller, s |
|---|---|---|---|
| n1 | i1903gy | 9 creatures | 2.8 6.2 1.6 0 |
| h3 | members' rule, first form; no gathermax command; ended 18 to 51 s into the stands | 9 | 6.0 2.5 0 0 |
| h4 | members' rule, second form | 9 | 0 0.8 14.2 3.8 |
| h5 | with the wait point 20 yd off the stand; members still released at the turn back | 9 | 0 0 3.7 0 |
| **h6** | **44a40ca2946, the committed build** (hm, hn, ho, hp) | **4** | **0 0 0 0** |

h5 differs from the committed build only in the release: `Advance` set the wait point to the stand at the turn back, so the distance rule never applied. In hk the shaman and the Feral reached the stand
with the puller 30 and 23 yd off. In h6 `stand_clear` comes 0.7 to 1.9 s after `regroup`.

The 9-creature gathers beside each other:

| | n1 | h5 (hi, hj, hk, hl) | n1 median | h5 median |
|---|---|---|---|---|
| 80% of the creatures fight, s | 13.3 11.1 11.1 13.0 | 11.0 11.5 11.8 11.6 | 12.1 | 11.5 |
| draw, s | 14.6 18.4 14.8 12.4 | 15.5 14.8 13.7 13.4 | 14.7 | 14.3 |
| stand, s | 17.5 21.0 19.5 15.0 | 20.4 18.7 20.1 15.4 | 18.5 | 19.4 |
| lost in the draw, % | 51 129 9 12 | 15 48 26 35 | 32 | 31 |
| lost by the stand, % | 59 129 13 14 | 40 64 44 55 | 37 | 50 |
| creatures swinging at a member by stand+20 s | 2 0 0 0 | 0 0 0 0 | 0 | 0 |

- The draw is not shorter and the loss is not smaller beyond the spread of four parties. The loss in the 5 s after the turn is higher (median 21% against 3%); the cause was not looked for.
- h6 is no comparison for the draw: 5.3 to 5.6 s, 80% at 5.8 to 7.6 s, no health lost, on 4 creatures. Its capacity projection refused 6 creatures that every wave before had accepted. The build does not touch the projection.
  The likely cause is the slice database's `learned` rows of `bot_gather_incoming`, which the earlier waves wrote (`incoming-learned.txt`), the fights after a tank's logout among them. It was not tested by clearing them.
- No walk back held a loose creature in any wave, n1 included, so the `SecureDrawn` change had no occasion.
- Nobody died by stand+30 s in h4, h5 and h6. Every death in h3 and h4 follows the tank's logout: `bots delete` took the tank first (its `Pool.roster.deleted` row comes 2 s after the logout). They are no result. Later deaths before the end: h5 hi Feral stand+67 s, hj Restoration stand+70 s, h6 hn Restoration stand+82 s.

## What the next party run must show (full gathers, with the tagger patch)

- No `tag_skip` in a first gather with a tagger; the tagger's five creatures fight by the stand (`tg.py`, `ph.py`).
- `regroup` at a median of 12 s or less in first gathers of 16, and all creatures of the plan fighting (`cmp.py`).
- No damage dealer within 12 yd of the stand 2 s or more before the puller (`ms.py`).
- The tank's loss by the stand below the recorded median of 115-132%. If it is not, look at the seconds after the turn first.
- No creature first struck by Acid Rain in a draw (`sg4.py`), and no member dead in a draw for want of a Healing Stream Totem.

## Open

- The committed build has not drawn 9 or more creatures. The members' release on a long walk back is seen only on 4 creatures and in the replay.
- The walk back is longer than the straight way when hazard avoidance sends the tank back out: h4 hg 11.2 s for 58 yd with five hazard claims, h5 hk 6.4 s for 40 yd with one.
- The tagger's walk uses no Sprint or Grappling Hook; the reference Outlaw does and tags 510 4-5 s after the door, ours arrives at about 10 s.
- A Surging Totem still standing where the next draw passes.

Readers use `g.py` and `ex.py` of i1903gy with pickles in `/tmp/gy`; `NEW=n1,h5` selects files.
