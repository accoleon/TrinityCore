# Stage camera: a group block's `camera <Name>` (item 1862)

## Mechanism

`camera <Name> [self|manual]` is a property of a `party`/`raid` block (BotStageFile.cpp group loop): the name must be a
member of that block, a file has one camera. The parser marks the camera's `Create` action (`BotStageAction::Camera`)
and the group action (`CameraName`, `CameraSelf`).

- **Create** (`BotStageMgr::Execute`, Kind::Create): the client's game account is the first game account of the
  battle.net account `Bot.Stage.CameraAccount` (default `test@test`, the slice client's `CLIENT_ACCOUNT_NAME`;
  `ResolveCameraAccount`). A new camera is created on that account (a ready `BotAccountTicket` in place of
  `RequestBotAccount`); an existing roster bot on another account is logged out (parked) and, once offline, moved
  (`MoveCameraCharacter`: `CHAR_UPD_ACCOUNT_BY_GUID`, realm character counts, character cache, roster account). A client
  session on that account fails the line; another bot holding it (an earlier camera) is logged out (parked).
- **Group** (Kind::Group): the camera's deserter (71041) and dungeon cooldown (71328) auras are removed before the
  group forms; a `finder` block without `cleared` reports the line only once the camera stands on the instance map
  (`StepCameraEntry`); with `cleared`, `StepClear` already waits for every member on the map.
- **Handover**: the camera stays a bot session on the client's account until the client logs in. The core's
  `World::AddSession_` -> `BotMgr::ReleaseSessionForAccount` logs the bot out (inside the instance, so the group,
  LFG state and instance binding are kept), the character list shows it, and Enter World loads it back into its
  group's instance (`Player::LoadFromDB`'s raid finder rejoin). `UpdateCameras` sees the client's session holding
  the character in the world and, 5 s later, calls `BotMgr::EnableSelfBot` (unless `manual`).

## Results (slice i1862)

- `stockade-camera.stage` (party, `finder 12`, camera the tank Camtank): 31/31 ok; the client entered as Camtank in
  The Stockade, map 34 instance 1, party of 5; self-bot on; tanking in the screenshot.
- `twin-fangs-camera.stage` (`docs/reference/wcl/3421-raid-finder-twin-fangs.stage` + `camera Traefoumian`, a
  Restoration Druid): 208/208 ok; the earlier camera Camtank, logged in as a bot on account 1 after the restart, was
  parked for it; the client entered as Traefoumian in Pit of Fangs, map 3004 instance 2, group of 25; the raid frames
  show 25, Damage Done and Healing Done windows are up; self-bot on, it heals and casts in the Twin Fangs pull.
- `camera.check`: 7/7 PASS (`observe i1862 check --since-boot`).
- `camera-refused.stage`, `camera-twice.stage`: refused by `.bots stage check` and `stage-library check --fail-on parse`.

The character list selects its first row (WTF/Account/<account>/character-list-order.txt); with the camera not
first the client selected Andra. The root-repo seed change (branch `work/i1862-camera`) writes the camera first.

Screenshots and the stage `.out` files: RAW-WINDOWS.md.

## The move of an existing bot

`camera-move.stage` names Camheal, a roster bot on game account 39, as a `manual` camera: `L2 exists 0 Camheal create
1 5 1 camera | Bot 'Camheal' already exists (guid Player-1-00000060), mode staged; the camera moved from game account 39
to the client's game account 1.`; the earlier camera Traefoumian, online as a bot on account 1, was parked for it.
