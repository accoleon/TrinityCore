# Raw windows (item 1563, camera modes)

Clips and stills live outside the tree, in `/home/accoleon/wowmidnight-runtime/evidence/i1563/camera/`:

| file | md5 | what |
|---|---|---|
| mode2-spectator.mp4 | 74ddc3173deed8de72ea60fb43f25fea | 358 s, spectator (not in the group) following the all-bot Ruby Life Pools party, 14:02:24-14:08:21 PST |
| mode1-queue-follow-then-invisible-stall.mp4 | 0103743b7637007af65539228f4bee3f | 754 s, queue for The Stockade on video, in-group follow (visible), switch to invisible at 14:27:47, puller-follows-leader stall from ~14:26 (fixed by 5b5dd017e9) |
| variant-gm-queue-invisible-ruby.mp4 | f5de69750b4e2de73a32cbca3787e1c2 | 1277 s, GM queue (random Dragonflight -> Ruby Life Pools), invisible camera, run stalls at the Kokia Blazehoof route row as all-bot runs do |
| variant-gm-queue-invisible-stockade-full.mp4 | 8614ba0b5ab9a11b370decfb486b200e | 1138 s, GM queue for The Stockade on video -> invisible camera -> full clear; final boss Hogger dies 15:12:10, run.end ended_by=finder_complete 15:12:10.478 |
| 20261207-140215-spectator-arrive.png | 084d6f7bdb4dea28286884099edcce1c | spectator after `.appear` |
| 20261207-140453-spectator-follow.png | 01d1056e82af5b1cef0063f403627211 | spectator following in combat |
| 20261207-140652-spectator-follow2.png | 5c2ec2743fd963792984824218ac01f3 | spectator following |
| 20261207-140819-spectator-follow3.png | 37f4a57217ff40defec34a0e6208fc59 | spectator following |
| mode2-gm-on-cannot-follow.png | c3f3d764c3e7554b595be4d9ca2e8cc2 | "You can't follow that unit." with `.gm on` |
| 20261207-142318-m1-follow1.png | 41ff9efa436200aa14aa938e65597fa2 | in-group follow (game menu open by a stray Escape) |
| 20261207-142602-m1-follow2.png | a56a0a46a31cfa13b4a3588c8aab0a42 | follow broken after the tank's charge, 31 yd back |
| 20261207-142630-m1-follow3.png | 5015747be9de112b07c08dcaa932eb96 | follow re-established with `.appear` |
| 20261207-143440-v-follow1.png | b2f8245fa1482faa1535137457c188fd | invisible camera blocked by terrain (straight-line follow) |
| 20261207-144415-v-follow2.png | a65fa37eac71eb73239aca71a2615c38 | invisible camera following the party |
| 20261207-151332-v-stockade-end.png | effda47fef3ed66fe4ad3f3b5eba0d84 | after the final boss |

Server.log / Bots.log / bots-events.sqlite of the run: `stacks/active/i1563-1080/logs/worldserver/` (slice-local).
