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
