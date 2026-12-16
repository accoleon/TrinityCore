# Raid finder wing 1 scenario, read by the client

Slice i1823sc, instance 4 of map 3004 difficulty 17, created for LFGDungeons 3316 (Server.log:
`The Venomous Abyss: instance 4 difficulty 17 created for LFGDungeons 3316: gate mode raid finder wing The Soulcoilers`).
Client character Andra is a GM observer (`.gm on`, `.gm visible off`, `.bots view Doukrath`) inside the instance.
During a boss pull the client is in chat messaging lockdown (pixel bar `chat_lockdown: 1`), so `.wth` replies come
only between pulls.

## Before Nek'zali's kill

Screenshot during the pull (raw, archived): the objective tracker shows Dungeon / The Soulcoilers /
0/1 Nek'zali the Soulcoiler defeated / 0/1 The Twin Fangs defeated.

## After Nek'zali's kill

`tools/observe/observe i1823sc wth eval Andra 'return C_ScenarioInfo.GetScenarioInfo()'`
```
req=5 player=Andra ok=1
{"results":[{"area":"UNKNOWN","currentStage":1,"flags":18,"isComplete":false,"money":0,"name":"The Venomous Abyss","numStages":1,"scenarioID":3505,"type":3,"xp":0}]}
```
`... 'return C_ScenarioInfo.GetScenarioStepInfo()'`
```
req=6 player=Andra ok=1
{"results":[{"description":"Nek'zali the Soulcoiler once again threatens to unleash untold horrors upon Azeroth.","isBonusStep":false,"isForCurrentStepOnly":false,"numCriteria":2,"rewardQuestID":0,"shouldShowBonusObjective":false,"spells":{},"stepFailed":false,"stepID":17326,"title":"The Soulcoilers"}]}
```
`... 'return C_ScenarioInfo.GetCriteriaInfo(1), C_ScenarioInfo.GetCriteriaInfo(2)'`
```
req=7 player=Andra ok=1
{"results":[{"assetID":3470,"completed":true,"criteriaID":116469,"criteriaType":165,"description":"Nek'zali the Soulcoiler defeated","duration":0,"elapsed":7,"failed":false,"flags":0,"isFormatted":false,"isWeightedProgress":false,"quantity":1,"quantityString":"1","totalQuantity":1},{"assetID":3421,"completed":false,"criteriaID":116470,"criteriaType":165,"description":"The Twin Fangs defeated","duration":0,"elapsed":0,"failed":false,"flags":0,"isFormatted":false,"isWeightedProgress":false,"quantity":0,"quantityString":"0","totalQuantity":1}]}
```

The raid left the instance 6 s after The Twin Fangs' kill and `.bots view` moved the observer to map 1, so the
post-kill reads of this first run (req 8-10) returned an empty scenario: `{"results":{}}`, `C_Scenario.IsInScenario()`
false. The second run (instance 5) read both criteria 0/1 before the pull (req 15) and 1/1 + 0/1 after Nek'zali
(req 17), and then its client dropped to the character list during the Twin Fangs pull
(`Player::RemoveFromWorld: Player 'Andra' ... has viewpoint (Entry:0, Type: 6) when removed from world`). The
third run records the client's scenario events in a frame registered before the raid enters.

## Instance 5, fresh run, before the pull

`... 'return C_ScenarioInfo.GetScenarioInfo(),C_ScenarioInfo.GetCriteriaInfo(1),C_ScenarioInfo.GetCriteriaInfo(2)'`
```
req=15 player=Andra ok=1
{"results":[{"area":"UNKNOWN","currentStage":1,"flags":18,"isComplete":false,"money":0,"name":"The Venomous Abyss","numStages":1,"scenarioID":3505,"type":3,"xp":0},{"assetID":3470,"completed":false,"criteriaID":116469,"criteriaType":165,"description":"Nek'zali the Soulcoiler defeated","duration":0,"elapsed":0,"failed":false,"flags":0,"isFormatted":false,"isWeightedProgress":false,"quantity":0,"quantityString":"0","totalQuantity":1},{"assetID":3421,"completed":false,"criteriaID":116470,"criteriaType":165,"description":"The Twin Fangs defeated","duration":0,"elapsed":0,"failed":false,"flags":0,"isFormatted":false,"isWeightedProgress":false,"quantity":0,"quantityString":"0","totalQuantity":1}]}
```
After Nek'zali's kill (instance 5):
```
req=17 player=Andra ok=1
{"results":[{"assetID":3470,"completed":true,"criteriaID":116469,"criteriaType":165,"description":"Nek'zali the Soulcoiler defeated","duration":0,"elapsed":6,"failed":false,"flags":0,"isFormatted":false,"isWeightedProgress":false,"quantity":1,"quantityString":"1","totalQuantity":1},{"assetID":3421,"completed":false,"criteriaID":116470,"criteriaType":165,"description":"The Twin Fangs defeated","duration":0,"elapsed":0,"failed":false,"flags":0,"isFormatted":false,"isWeightedProgress":false,"quantity":0,"quantityString":"0","totalQuantity":1}]}
```

## Instance 6, the whole run from the client's scenario events

Recorder (two evals before the raid entered): a frame on SCENARIO_UPDATE, SCENARIO_CRITERIA_UPDATE and
SCENARIO_COMPLETED appends `<event> <scenarioID> <criterion 1 quantity>/<criterion 2 quantity> <client time>` to `H`
(-1 = no criteria on the current step). Read right after `Ithraz (257368) corpse loot` (the kill):
`... 'return H, C_Scenario.IsInScenario(), C_ScenarioInfo.GetScenarioInfo()'`
```
req=22 player=Andra ok=1
{"results":[["SCENARIO_UPDATE 0 -1/-1 17:51:59","SCENARIO_UPDATE 3505 0/0 17:51:59","SCENARIO_CRITERIA_UPDATE 3505 1/0 17:56:33", ... 25 identical "SCENARIO_CRITERIA_UPDATE 3505 1/0 17:56:33" in all ...,"SCENARIO_CRITERIA_UPDATE 3505 1/1 18:04:34","SCENARIO_CRITERIA_UPDATE 3505 -1/-1 18:04:34","SCENARIO_CRITERIA_UPDATE 3505 -1/-1 18:04:34","SCENARIO_UPDATE 3505 -1/-1 18:04:34","SCENARIO_COMPLETED 3505 -1/-1 18:04:34","SCENARIO_UPDATE 0 -1/-1 18:04:40"],false]}
```
Entry 0/1 + 0/1 (instance 6 read 45 s after entry: `GetCriteriaInfo(1).quantity` 0, GetInstanceInfo `The Venomous
Abyss`, raid, 17, Looking For Raid, map 3004), 1/1 + 0/1 at Nek'zali's kill, 1/1 + 1/1 at The Twin Fangs' kill, then
the step completes and SCENARIO_COMPLETED 3505 fires; the raid leaves 6 s later and the scenario ends.
The 25 criteria updates at Nek'zali's kill are one per raid member's kill credit.
