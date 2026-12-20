# Den of Nalorakk: where each chained gather stands (reference Rq8vjW6TXLaMwYPA#1, +24)

Sources: the Warcraft Logs positions of the five players per second (`ref_party_pos.py A B`; game x = wcl y/100, game y =
-wcl x/100; `ref-party-10-45.txt`, `ref-party-100-140.txt`), the tank's casts and the melee swings on it
(`../i1903bp/ref_gather.py 16 45`), and frames of both streams. Times are fight seconds (log); file time = fight + 2.1 s
in both streams (`mplus-ref show 26582959`: fight 0 = video 786.1 s Shaman / 1066.1 s Outlaw, files start at 784 / 1064);
the keystone timer reads fight - 14.9 s (Shaman frame file 27 shows 0:10, file 34 shows 0:17).

Frames read (Read tool on `ffmpeg -ss T -frames:v 1 -vf scale=960:-1`, not copied):
Shaman `mplus-26582959-shaman-restoration-v2942510403-s784-e2492.mp4` file 22, 27, 30, 34, 37, 46;
Outlaw `mplus-26582959-rogue-outlaw-v2942506026-s1064-e2772.mp4` file 22, 27, 30, 34, 37; route pull 10: i1903bt's Shaman
frames 109-130 (`../i1903bt/README.md`).

| gather (guide chain) | where the party stands | who tags what | where the pack is fought | healer's totems at the stand | guide line |
|---|---|---|---|---|---|
| first gather: route pulls 1-8 (chain 12), fight 16-33 s | (4301-4307, -5029..-5036) from 31-33 s: the Earthwhisper Tenders' spot of route pulls 6/8 (spawns 11000539 (4298,-5039), 11000528 (4299,-5045)) | split: Outlaw Saps a Keen-Eyed Striker (19.3 s, spawn 11000596 at (4289,-4959) left alone), Pistol Shots route pull 1's Thornclaw Gatherers at (4272,-5003)/(4263,-5003) (20.8 s) and route pull 4's Territorial Matriarch at (4259,-5051) (25.8 s) and brings them to the stand (Sprint 19.8, Feint 27.6); the Brewmaster Rolls south from the arrival, Provokes route pull 2's Gatherer at (4341,-5018) (20.6 s), Keg Smashes the route pull 5 Matriarch (26.1 s) at (4321,-5094), Provokes the Spirit of Hunger (28.8 s) and walks back north to the stand (26 s (4321,-5094) -> 31 s (4308,-5044) -> 33 s (4305,-5036)); party chat 'we split the room in 2', 'monksea should do the ones up toward exit of boss' (Outlaw frame 22-30) | at the stand: the packs close on the Brewmaster from all sides 30-38 s (Outlaw frame 37 = key 0:22: Gatherers, Yearlings, Matriarch walking in, the Tender kicked); melee swings on the tank: 4 in the gather (24.5-29.3 s), arrivals 30.1-37.8 s | Shaman: Gather Berries at (4301,-4981) 24.9 s (Offerings 1/6, frame 34), Wind Rush Totem 28.5 s at (4314,-5018) on its way in (frame 37 = key 0:20, the green circle), Stormstream Totem 32.2 s at the stand (frame 46 tooltip), Bloodlust 34.3 s, Surging Totem 38.5 s. No Capacitor Totem: its only cast before 900 s is at 623.75 s in the valley walk (route pull 17-18) | `stand chain 12 party 4303.0 -5033.0 100.3 tag 11000510,11000513,11000527,11000506,11000522` |
| route pull 9 (single, 69 s) | not a chain | - | - | - | none |
| route pulls 10-12 (chain 21), fight 108-126 s | at the tank: it stands at (4130,-5124) by the last pack at 122 s and steps back east to (4138-4147, -5114..-5120); the party arrives 123-126 s and settles at (4140-4145, -5117..-5125) | the Brewmaster alone (Keg Smash route 10 at (4192,-5085) 114 s, Ring of Peace 116.5, Provoke route 11 Gatherer 117.6, Keg Smash route 12 Matriarch 119.9, Blackout Kick the Tender 122.2); every member leaves route pull 9's fight 109-113 s and follows (Outlaw Grappling Hook 113.3, Shaman Ghost Wolf 114.6, Warrior Heroic Leap 121.1) | at the tank's last pack, the bank west of the stream | Surging Totem 122.7 s, Healing Stream Totem 134.5 | `stand chain 21 tank` |
| route pull 16 (chain 51), 517-535 s | the party walks down the valley with the tank: tank (4241,-5418) 519 -> (4237,-5467) 523 -> (4260,-5453) 527, members within 10 yd from 527 s | the Brewmaster | (4250-4264, -5443..-5453) | Surging Totem 541.3, Stormstream 542.9 | `stand chain 51 tank` |
| route pulls 18-20 (chain 61), 642-690 s | the party follows the tank: tank (4256,-5626) 642 -> (4405,-5532) 660; members (4384,-5565)..(4402,-5533) 660-663 | the Brewmaster (Provoke Keen-Eyed Striker 617.5) | (4405,-5532), then (4494,-5540) 681 | Stormstream 616.1, Capacitor 623.75 (before the walk), Surging 632.5 | `stand chain 61 tank` |
| route pull 21 (chain 81), 776-804 s | the party follows the tank north 10-20 yd behind: tank (4488,-5452) 782 -> (4512,-5296) 798, members (4509,-5325)..(4516,-5305) 798 | the Brewmaster | (4512-4518, -5296..-5305) | - | `stand chain 81 tank` |
| chains 11, 52, 62, 71, 72 and the Heart of Rage chains 111-116 | not read (chain 11 is mostly the carried route pulls 13-14) | | | | no line (the puller brings the pack back to the members' wait point) |

The bots' first gather did not exist before this set: the old `pull 12` (11000513, 11000510, 11000596, 11000540) held only
route pull 1 on the route (the other two spawns are walked past), so `MakePlan` added nothing and logged
`nothing_to_gather` (9 of 9 in i1903bt wave 2) and route pulls 1-8 were pulled one by one. `pull 12` now lists the 17
spawns of route pulls 1-8.
