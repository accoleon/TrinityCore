# Arator's Journey, 86840 to 86844: sources and state

Built: 86840, 86841 (`2026_12_26_14_world_arator_journey_lights_hope.sql`). Not built: 86842, 86843, 86844.
Conversation id = first ConversationLine id + 900000. Speakers: Arator 241255, Faol 237601, Tyrosus 237594.

## Videos (reference/media/ar-*.mp4)
fabGYFqAbd4 (86840), IrgSGAlH_3k (86841), MUyoADEA8j0 (86842-86844, end cut), lkaATJIO9eQ (86842), j92QxyY0B6E (monastery, not read).

## Facts the client data gives
- Objective type 21 is KILL_WITH_LABEL: 5210 is a CreatureLabel (both Scourge entries), not a criteria tree.
- 86843 and 86844 play on map 2857 "Scarlet Halls" (InstanceType 0, UiMap 2438, areas 16170-16172), a world map with the geometry and
  coordinates of map 1001. Maps, vmaps and mmaps of 2857 exist. 237602, 240714, 241311 already stand there.
- 86842 plays at Light's Hope and in the Scarlet Monastery building on map 0. Quest POIs: 253953 at 2261 -5266 81 (optional), 242627 at 2843 -693 139
  (optional), 240714 at 2874 -823 160 (required), 248044 at 2866 -822 160 (sequenced: the portal). Client area trigger 614 (2865 -823 160) is
  that portal; its areatrigger_teleport leads to dungeon map 1001. The quest needs it to lead to 2857 near 1067 513 3.
- 86844 map points on 2857: Meyer 1097 465 0 (patrols), Aelyse 1207 444 0, Benthar 1299 550 13; Faol's turn-in 1258 539 13.
- creature_questitem holds 237579 (Meyer) and 237576 (Benthar), not 237761: Aelyse yields and hands her sword over.

## Line chains (first line > next)
| when | lines |
|---|---|
| 86842 accepted | 79884 Arator > 79885 Faol |
| "Stay awhile and listen" 253953 | 84678 Arator > 84679-84684 > 84828 > 84829 > 84830 > 85786 > 84831 > 84832 |
| 86843/86844 accepted | 79906 Arator > 82942 (silent) > 79907 Faol |
| Meyer: engaged, dying, after | 82529; 82530; 82152 (silent) > 79973 Arator |
| Aelyse: engaged, yields, after | 82532; 82531 Aelyse > 82947 Arator; 82151 (silent) > 79975 Arator |
| Benthar: engaged, dying, after | 82539; 82540; 82153 (silent) > 79974 Arator, or 91425 > 82938 Faol (not seen in a video) |

## Seen on retail, not built
Arator walks beside the player in 86841 and fights beside the player on map 2857. Tyrosus has two gossip options (texts 290553, 293577).
Line 85654 ("I forgot that statue was here") is said between Uther's kit and Lena's stein.

## Client check of 86840 and 86841
Stage `arator-client.stage`, `arator-client.test` (run-test exit 0), `arator-client.check` (`arator-client-check.txt`, 5 passed), WTH replies
`arator-client-wth.txt`, frames and logs in RAW-WINDOWS.md.
- The Scourge is visible while 86840 is in progress, and no Scourge nameplate stands on a spawn point once it is rewarded. Objective 462372 counts
  23 of 23 with the bar at 83%; the bar reaches 100% some kills later and the quest completes then (`arator-client-kills.txt`).
- Every conversation of both quests prints its lines in the client under the speaker's name; the talking head shows the text, and its
  portrait frames the speaker's body instead of the face (`UiCameraID` 0).
- The Sanctum's floor is at 47.05 (stein, crystal, hammer) and 51.66 (book, healing kit). The relics lie on it; retail lays each on a stone
  table, whose model is not known and which is not spawned. The server's height data agrees with the client at these spots.
- Objective 459949 (241255) is sequenced after 466180 (254057), so the chapel door's areatrigger gives 254057 on the way out.
- Lord Maxwell Tyrosus and Alonsus Faol offer 86842 without a prerequisite, so before 86841 as well as after it.
- A self-bot's login does not keep the stage's guide: the route is set again with `.bots goal <bot> questing` and `.bots guide stage`.
- The level 20 warrior's phase shift lists no phase and it takes no damage; the nearest Scourge spawn is 66 yd from it.
