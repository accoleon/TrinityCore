# item 233 phase 1 - skyriding (slice sky233)

## Code
- DriveCapability + DriveCapabilityTier DB2 stores/loaders/hotfix selects (ported from RoleplayCore; field layout == DB2Metadata.h DriveCapabilityMeta(17)/TierMeta(5), build 12.1.0.69933).
- Migration: sql/updates/hotfixes/master/2026_10_11_01_hotfixes_skyriding_drive_capability_tables.sql (CREATE TABLE IF NOT EXISTS drive_capability / drive_capability_tier); `wow-sql-migration check` verdict ok; applied row read back from hotfixes.updates.
- `Skyriding.Enable` (default 0) in World.cpp config table + worldserver.conf.dist. 0 => `AddAura(404468)` in Player::_LoadAuras unchanged; 1 => skipped, and `Player::UpdateFlightStyleAura()` (called from Player::UpdateArea) forces 404468 only where `Player::IsAdvancedFlyableArea()` is false.
- Area gate `IsAdvancedFlyableArea()`: AreaTable.MountFlags has AllowFlyingMounts AND a MountCapability row with FlightCapabilityID (record present in sFlightCapabilityStore) is valid for the map (ReqMapID -1/map) and area. Client data analysis: MountCapability 462 (FlightCapability 1, mod aura 406095, needs spell 376777) has PlayerCondition 96927 = NOT aura 404468 AND ModifierTree 189504 (level within ContentTuning 2856 = level>=10). So the only server-side switch that stops the client from picking the skyriding capability is the forced 404468 aura. AreaTable.MountFlags does not discriminate Khaz Algar (51/54 areas = 15) from Eastern Kingdoms (1050/1071 = 15).

## Boot log
`>> Skyriding stores: DriveCapability 17 rows, DriveCapabilityTier 48 rows, FlightCapability 20 rows` (Server.log, sky233); `>> Initialized 376 DB2 data stores`.

## Client arms - NOT COMPLETED (time cap)
Setup that worked: Chana (guid 1) set to level 80 via console, `tele name Chana Dornogal` while offline (map 2552 zone 14771), character_spell rows 376777/360954/33388/34090 inserted offline, `./client.sh sky233 click 640 360 left` is needed to focus the game before `key Num_Lock` (autorun) moves the character (pos 2663.1 -> 2635.1). Highland Drake (spell 360954, MountTypeID 402 -> MountCapability 462) was applied (character_aura 360954) but the character never took off, so no SKYSPEED line (temporary measurement log in HandleMovementOpcode, category server.loading) was produced in arm A and arm B (Skyriding.Enable=1) was not run. Screenshots cannot be read by the agent here (noise-guard hook blocks image Reads), so the client state (mounted? panel?) was inferred from DB only.
Remaining: arm A/B runs with an in-world confirmation that the mount is flying-capable (jump x2 / take-off), then compare SKYSPEED speed3d / z.
