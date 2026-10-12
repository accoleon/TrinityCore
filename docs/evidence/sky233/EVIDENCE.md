# item 233 phase 1 - skyriding (slice sky233)

## Code
- DriveCapability + DriveCapabilityTier DB2 stores/loaders/hotfix selects (ported from RoleplayCore; field layout == DB2Metadata.h DriveCapabilityMeta(17)/TierMeta(5), build 12.1.0.69933).
- Migration: sql/updates/hotfixes/master/2026_10_11_01_hotfixes_skyriding_drive_capability_tables.sql (CREATE TABLE IF NOT EXISTS drive_capability / drive_capability_tier); `wow-sql-migration check` verdict ok; applied row read back from hotfixes.updates.
- `Skyriding.Enable` (default 0) in World.cpp config table + worldserver.conf.dist. 0 => `AddAura(404468)` in Player::_LoadAuras unchanged; 1 => skipped, and `Player::UpdateFlightStyleAura()` (called from Player::UpdateArea) forces 404468 only where `Player::IsAdvancedFlyableArea()` is false.
- Area gate `IsAdvancedFlyableArea()`: AreaTable.MountFlags has AllowFlyingMounts AND a MountCapability row with FlightCapabilityID (record present in sFlightCapabilityStore) is valid for the map (ReqMapID -1/map) and area. Client data analysis: MountCapability 462 (FlightCapability 1, mod aura 406095, needs spell 376777) has PlayerCondition 96927 = NOT aura 404468 AND ModifierTree 189504 (level within ContentTuning 2856 = level>=10). So the only server-side switch that stops the client from picking the skyriding capability is the forced 404468 aura. AreaTable.MountFlags does not discriminate Khaz Algar (51/54 areas = 15) from Eastern Kingdoms (1050/1071 = 15).

## Boot log
`>> Skyriding stores: DriveCapability 17 rows, DriveCapabilityTier 48 rows, FlightCapability 20 rows` (Server.log, sky233); `>> Initialized 376 DB2 data stores`.

## Client arms (run 2026-10-11, Chana lvl 80, Hallowfall map 2601, Highland Drake 360954)
Raw logs/screenshots: stacks/evidence-archive-2026-10-11/docs/evidence/sky233/ (RAW-WINDOWS.md). Console `tele name Chana Hallowfall`; mount via `/cast Highland Drake`; take-off space x2; Num_Lock autorun ~20 s.

| | arm A Skyriding.Enable=0 | arm B Skyriding.Enable=1 |
|---|---|---|
| client IsMounted/IsFlying/IsAdvancedFlyableArea | true/true/false (Crossroads Plaza) | true/false(grounded)/true, then flying |
| CMSG_MOVE_SET_ADV_FLY | 0 | 4 (flags 0x624000800000 ...) |
| adv flag in SKYSPEED | adv=0, flags 0x4001800001 (FLYING|CAN_FLY) | adv=1, flags 0x624000800000 (ADV_FLYING|CAN_ADV_FLY|CAN_FLY) |
| player flightSpeed | 43.68 | 34.44 |
| speed3d | steady 43.6-43.8 yd/s, z flat 12 s (-146.1), then pitch climb -146 -> -63 | 11.4-12.5 yd/s then 14.5-16.8 yd/s (>14.0), z falls -66 -> -290 (gravity/glide, no climb input) |

Verdict: Enable=1 changes the client to advanced flying (ADV_FLYING movement mode, 4 ADV_FLY toggles, different speed model, gravity descent); Enable=0 keeps classic flight at 43.7 yd/s. Note the premise "arm A holds 14.0" was wrong: classic drake flight is 43.68. Arm B exceeds 14.0 (16.8 peak) with ASCEND-less input; no server-side speed cap clamps it.
Phase-2 gaps not yet probed (no evidence of blocking): server speed model for adv fly (SetDriveCapabilityID / vigor / SMSG_MOVE_SET_ADV_FLY_* speeds) is not sent, so speed comes from the client's own DriveCapability data. Screens: a1/d1/d2 (A), e3/e4/e5 (B).
