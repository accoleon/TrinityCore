# i1378y: which world quests are active

## How retail decides it

| fact | source |
|---|---|
| `QuestV2CliTask` gives a task quest a WorldStateExpression (field 18), a PlayerCondition (field 5) and its QuestInfo type (field 19). The client shows the quest while both hold. | client data, build 71586; seen on the client: with the world state sent, 96591 stayed inactive until the character had a hunt in the zone |
| A world quest's expression is `world state == value`. Quests on the same world state with other values cannot be active together, so they take turns. 30562 Eversong Woods, 30563 Zul'Aman, 30564 Harandar, 30565 Voidstorm: six Prey quests each (Apex Predator, Concealed Threat, Endurance Hunter, Venom Ambush, Venomblade Burrows, Abandoned Camp); 31876 Coiled Isle: three. | client data, `world_quest_rows.py` |
| `WorldQuestUpdateInfo`: LastUpdate = start of the activation, Timer = its whole length in seconds, VariableID and Value = that world state. | LegionCore-Reforged `QuestData.cpp`; the client's `GetQuestTimeLeftSeconds` gives LastUpdate + Timer - now |
| The place on the map comes from the client's own quest blobs. | the pin stands in the area with no server row for it |
| The Prey world quests are shown only on a hunt: their condition asks for data element 141 = the zone and 144 = 1, the elements PreyHuntMgr writes. | client data (ModifierTree 402695, 452705) |
| Duration: Prey 14, 11, 4, 6 and 13 hours by zone; three days for 92122, 92582, 92731; world boss and special assignment weekly. | todayinwow.com pages (that site's estimates), warcraft.wiki.gg |
| Rare 36 hours, dungeon 3 days | one player on the Blizzard forums, 2019 |
| every other duration in `world_quest_duration` | estimate |
| At the end the quest leaves the log and its progress is lost. | one shop's blog and LegionCore; no video or Blizzard text found |
| Which value comes next, a pause between two activations | no source; drawn at random, no pause (estimate) |

Research run: `/home/accoleon/wowmidnight-runtime/research/20261223T161508Z-world-of-warcraft-world-quests-retail-an/findings.md`.

## What the server does

`WorldQuestMgr` lets only quests with a quest giver or a task quest area take turns: 263 quests on 112 world states. A quest
that is alone on its world state is active again at once when its time ends. A Prey world state has one such quest, so Venom
Ambush is always active in its zone, with an end; the other five of a zone join when they get an area.

## Check

Slice rows: 30562 active 600 s, pause 90 s; 30564 active 200 s, pause 300 s (`world_quest_duration`). `run.txt` has the server's
and the client's lines, `rotation.check` the rows. Pictures: `RAW-WINDOWS.md`.
