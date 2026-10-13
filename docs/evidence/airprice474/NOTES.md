# Item 474 - air estimate in the travel-mode pick (slice airprice474)

Code (src/server/game/Bots): BotTravelMgr.h (BotTravelMode::Air, BotTravelState::NoFlight, BotTravelEstimate::Air);
BotTravelMgr.cpp EstimateTravelTime (air block after the walk/mount block), PickTravelMode (Air beats the best teleport-like mode
and walk/mount on price; non-Ready Air changes nothing), TryStartMount accepts Air.IsReady(), Describe/ThrottleKey carry "air";
constants AIR_SPEED_YPS=28, AIR_CRUISE_CLEARANCE=40, AIR_SKYRIDING_SPELL_ID=376777 next to MOUNT_SPEED_MULTIPLIER.
BotQuestMgr.cpp: `case BotTravelMode::Air` (mount once per step, logs "travelling by air"), route debug mode name "air".
Execution is unchanged: TryStartMount, then MoveToArriving -> TryFlyTo (probe/gating untouched).
Price = (cruise-sz + dist2d + cruise-dz)/speed (+2 s mount-up unless already on a flying capability; real GetSpeed(MOVE_FLIGHT) then).

Slice setup: Bot.AutoLogin Min 0 / Max 3 in the slice's configs/bots.d/bots.conf; bots swapped with `.bots logout/login`; routes staged by
UPDATE character_bot_route (guid 20 Ghostlands step 18; guid 13 Badlands step 0).

## A - Badlands (Everard, `.bots teleport Everard -6400 -2700 300 0`)
Bot 'Everard' step 166 travel estimate to (-7036, -2552) map 0: walk 90 s (...), mount 58 s (x1.6, +2 s mount-up, approx path), hearth n/a (...), taxi n/a (no flight master node within 400 yd), ..., air 29 s (28.0 yd/s, cruise +40, +2 s mount-up)
Bot 'Everard' step 166 travelling by air: 29 s vs walk 90 s mount 58 s (28.0 yd/s, cruise +40, +2 s mount-up)
Bot 'Everard' travelling by air: 626 yd, cruise z 443 (start z 298, target z 252), capability 494
Bot 'Everard' landed at -7036,-2552,252 (0 yd from the target), ground z 252
(Everard was already mounted, so TryStartMount returned false silently and no "air: mounted" line appears.)

## B - Ghostlands no-fly (Havoctest, `.bots teleport Havoctest 7260 -6850 100 530`, route staged at Ghostlands step 18)
Bot 'Havoctest' step 80 travel estimate to (7570, -6878) map 530: walk 42 s (...), mount 26 s (already mounted, 14.0 yd/s, approx path), hearth n/a (homebind on map 1481), taxi n/a (the bot is already at the node nearest the destination (node 83)), ..., air n/a (no-fly area (area 3433 mountflags lack AllowFlyingMounts))
Pick unchanged: mount (no "travelling by air"); TryFlyTo then logs "flight blocked/not allowed, ground mount: no-fly area ... (area 3433, mountflags 13)".
Note: Havoctest's own saved guide is Thousand Needles on map 1; there the estimate is cross-map ("air n/a (destination on another map)" -> taxi), as intended.

## C - taxi Ready vs air (Morlune, `.bots teleport Morlune -6677 -2433 275 0`, next to New Kargath node, Badlands route step 0)
Bot 'Morlune' step 12 travel estimate to (-6639, -3900) map 0: walk 161 s (...), mount 101 s (already mounted, 14.0 yd/s, approx path), ..., taxi 61 s (node 634 -> 635, 1 hop(s), 50 s in the air (measured), fare 50 copper, walk 23 yd to the master + 70 yd from the landing, approx path), ..., air 60 s (28.0 yd/s, cruise +40, +2 s mount-up)
Bot 'Morlune' step 12 travelling by air: 60 s vs walk 161 s mount 101 s (28.0 yd/s, cruise +40, +2 s mount-up)
Same at step 25: taxi 60 s vs air 59 s -> air. Step 7 (taxi n/a) air 93 s vs walk 256 s / mount 160 s -> air. Morlune's flights were not followed to landing in this run.
Observation: the 28 yd/s constant makes air barely cheaper than a measured short taxi (60 vs 61 s); tune AIR_SPEED_YPS from a measured flight if wanted
(Everard's measured leg: 653 yd in about 25 s plus climb, per fly472 notes).

Build clean; Bots.log has no ASSERT/Assertion/SIGSEGV. Raw: stacks/evidence-archive-2026-10-13/docs/evidence/airprice474/Bots-airprice474.log md5 67d7cb92d96f4fc90873fae7c1a47055

## Follow-up (airprice474b)
Raw: stacks/evidence-archive-2026-10-13/docs/evidence/airprice474/Bots-airprice474b.log md5 163f951acdf55e22572dce42a4efad9e. 0 ASSERT / 0 SIGSEGV.

Done (BotTravelMgr.cpp/.h, slice configs/bots.d/bots.conf):
- 1' `Bot.Travel.Fly.Speed` (default 65, clamped >= MIN_RUN_SPEED): `init.SetVelocity` in TryFlyTo's spline AND the air price speed; AIR_SPEED_YPS and the GetSpeed(MOVE_FLIGHT)/"flying now" branch removed (no mount-up when already flying kept). Not reloadable: read per call but flights/estimates need a restart in practice only because TryFlyTo memoises a Done leg per target; I used restarts.
- 2 PickTravelMode: airBeatsTeleport / groundSeconds / airBeatsGround locals, same semantics.
- 3 `BotTravelMgr::PlanFlightLine(bot,x,y,z) const -> FlightPlan{Ok,Refusal,Cruise,Dist2d,Length,Path}`; TryFlyTo and the estimate both call it; AIR_CRUISE_CLEARANCE removed. Note: "65.0 yd/s, cruise z 442, 874 yd line, +0 s mount-up".
- 4 MOUNT_UP_SECONDS 1.5 (notes print the float). 5 one-line comment in the air block (skyriding, no style switch).
- 6 TryFlyTo: fly only when plan.Length/Speed < dist2d/GetSpeed(MOVE_RUN); else DEBUG "flight not worth it: air X s vs ride Y s", leg.Refused (30 s retry). Re-summon code untouched (per orchestrator); the check runs after it.
- 7 Mount and Air estimates become MissingMount ("indoors: no mount here" / AllowGroundMounts missing) when the bot is not mounted and !IsOutdoors() or the area lacks AllowGroundMounts. Code-review/build only: no indoor spot was tried.

Evidence (Badlands recipe A, Morlune, 65 yd/s default, before the 3/4/6 commit):
Bot 'Morlune' step 166 travelling by air: 12 s vs walk 75 s mount 47 s (65.0 yd/s, cruise +40, +0 s mount-up)
After 3/4: ... travelling by air: 13 s vs walk 76 s mount 48 s (65.0 yd/s, cruise z 442, 818 yd line, +0 s mount-up)
After 6: Bot 'Morlune' travelling by air: 653 yd, cruise z 442 (start z 300, target z 252), capability 494 ; line 874 yd.
Position samples (.bots position every ~1.19 s incl. console latency), cruise: (-6553.2,-2664.4)@309.874 -> (-6883.2,-2587.7)@315.828 = 339 yd / 5.95 s = 57 yd/s (spline reaches ~57-59 measured with this sampling; climb/descent and the smoothing are slower than the nominal 65).
At Speed=8: "Bot 'Morlune' flight not worth it: air 294.8 s vs ride 157.0 s" and the bot rode/took a taxi.
At the default 65 a ~190 yd leg is still worth flying (air ~ (190+2*80)/65 = 5 s vs ride 13.6 s), so "not worth it" only shows with a lower speed or a very short hop; not shown at 65.

Not done: recipe B (Ghostlands, Havoctest): re-staging the route did not make the bot load the Ghostlands guide (bots load the guide for their level; no estimate was logged), so the no-fly refusal via PlanFlightLine and the mounted-on-flying-mount line were not captured. The Fly.Speed=30 run was not completed (TryFlyTo's per-target Done memo made the second run in the same boot ride; needs a restart per run).
Remaining: warband mount (separate run); indoor check live; B.

## Run 3 (airprice474c): one warband flying mount (Red Flying Cloud 130092)
Raw: stacks/evidence-archive-2026-10-13/docs/evidence/airprice474/Bots-airprice474c.log md5 f9e53c0d60a4cddf50fcbe835c4bc106. It holds only the LAST boot
(Bots.log truncates per start and a crash loop - see Pitfalls - reset it); the lines below were captured live before that and are verbatim.
0 ASSERT / 0 SIGSEGV in the final boot (`observe airprice474c logs --grep "ASSERT|SIGSEGV" --match count` -> 0 / 0).

Code (BotTravelMgr.cpp/.h only): constants BOT_MOUNT_SPELL=130092 / BOT_MOUNT_TYPE=437 (user quote in the comment); EnsureMountAbility grants through
`session->GetCollectionMgr()->AddMount(130092, MOUNT_STATUS_NONE)` once per battle.net account (`_warbandMountGranted`, because every bot session loads its OWN
CollectionMgr copy and cannot see a sibling's fresh insert) and LearnSpell if the bot lacks it; `_mountSpellByBot` = 130092, or 0 when GetMountCapability(437) is null;
a restored non-cloud MOUNTED aura (e.g. 458 saved at logout) is removed ("dismounted from spell 458"); FindRidableMountSpell and MountTypeCanFly and the
TryFlyTo re-summon block are deleted. AddMount returns false when the mount's PlayerCondition fails although it records the mount, so the grant verdict is the collection.

### A - grant (battle.net account 2 = every bot; verified via auth.battlenet_account_mounts and characters.character_spell)
Reset (server stopped first, else shutdown re-saves the in-memory mount): DELETE battlenet_account_mounts (2,130092) + character_spell 130092, boot.
Bot 'Trailbot' granted warband mount 130092 (Red Flying Cloud)          <- only line; sibling Furybot (same account) did not log it
after saveall: character_spell guids 6 and 7 both have 130092; auth.battlenet_account_mounts (2,130092,0)
restart (--sql): `grep -c "warband mount" Bots.log` -> 0 (no re-grant)
(Before the per-account set both bots logged the grant: first build, two lines.)

### B - Badlands recipe A, Everard (step 166), after the dismount fix, cloud
Bot 'Everard' dismounted from spell 458 (the bots use warband mount 130092)
Bot 'Everard' step 166 travel estimate to (-7036, -2552) map 0: walk 89 s ..., air 14 s (65.0 yd/s, cruise z 441, 841 yd line, +1.5 s mount-up)
Bot 'Everard' step 166 travelling by air: 14 s vs walk 89 s mount 57 s (65.0 yd/s, cruise z 441, 841 yd line, +1.5 s mount-up)
Bot 'Everard' travelling by air: 620 yd, cruise z 441 (start z 298, target z 252), capability 494
Bot 'Everard' landed at -7036,-2552,252 (0 yd from the target), ground z 252
(Before the fix Everard stayed on the restored mount 458 and TryFlyTo logged "capability 227" - a type-424 aura, not the cloud.)
Cruise speed: not re-sampled this run (run 2: ~57 yd/s measured at Speed 65). A 3251-yd line from (-10050,-2650) also priced "air 50 s (65.0 yd/s, cruise z 385, 3251 yd line, +0 s mount-up)".

### C - no-fly, Ghostlands map 530, Havoctest (staging as fly472: Bot.AutoLogin.Max 3, bots goal questing, teleport 7260 -6850 100 530)
Query first: AreaTable ContinentID=0 rows without AllowFlyingMounts are only duplicate/unreachable ids (Stranglethorn 5339, Redridge 13550, Lakeshire 12953, Andorhal 13650: the map data
returns the old flyable zone ids there; Andorhal was tried, flyable); so the no-fly proof is Ghostlands 3433 (MountFlags 13), where the line AND the start refuse.
Bot 'Havoctest' step 14 travel estimate to (7559, -6884) map 530: walk 39 s (...), air n/a (no-fly area (area 3433 mountflags lack AllowFlyingMounts))
Bot 'Havoctest' could not mount (spell 130092, result 0, mounted false)      <- cast has a cast time; mounted a tick later
Bot 'Havoctest' flight blocked/not allowed, ground mount: an area on the line refuses flying mounts
character_aura_effect (guid 20) after saveall: 130092 effect 0 amount 236  (cloud ground capability 236, speed aura 86458 amount 100 -> ~14 yd/s)
Havoctest reached (7560.2,-6888.8) on the ground.

### D - indoors: NOT done (no indoor coordinate known without trial; the code path "indoors: no mount here" is unchanged from run 2 and still code-review only).

### Pitfalls found in run 3
- Crash loop (exit 139 every ~24 s) while Everard logged in: my first TryFlyTo edit cut the "non-flying capability" refusal block together with the re-summon block, so cap was null at `cap->ID`
  (unmounted bot). Fixed (commit "restore the non-flying capability refusal"). Anyone editing TryFlyTo: that block sits AFTER the re-summon block and BEFORE the "not worth it" check.
- `observe console` that times out closes the console stdin and the worldserver exits 0 (two clean restarts at 08:23:57/08:24:21 were that, not crashes).
- Deleting a character's auras while offline and then logging it in leaves it "mounted" (7 yd/s estimate says "already mounted") - the crash above was found through it.
- TryFlyTo called for an unmounted bot logs "mount capability 0 here is not a flying one" - harmless: the Air mode mounts first.
- A bot's own session CollectionMgr is a private copy; any account-wide grant needs an in-process per-account latch.

## Run 4 (airprice474d): dismount only journal (collection) mounts
Raw: stacks/evidence-archive-2026-10-13/docs/evidence/airprice474/Bots-airprice474d.log md5 1f32aabc50a40ef6753585c297dfe680 (whole run, one boot).
Code: BotTravelMgr.cpp EnsureMountAbility: an aura-78 aura is "foreign" only if `sDB2Manager.GetMount(eff->GetId()) != nullptr` and id != BOT_MOUNT_SPELL; only that spell is removed (RemoveAurasDueToSpell). User's choice 2026-10-13 "Only collection mounts"; quest mounts are not in Mount.db2.
Slice conf: Bot.Travel.Fly.Speed = 65, AutoLogin Min 0 / Max 3.
### Badlands, Everard (guid 10, saved aura 458, step 166), `bots login Everard` then `bots teleport Everard -6400 -2700 300 0`
Bot 'Everard' dismounted from spell 458 (the bots use warband mount 130092)
Bot 'Everard' step 166 travelling by air: 15 s vs walk 92 s mount 59 s (65.0 yd/s, cruise z 441, 865 yd line, +1.5 s mount-up)
Bot 'Everard' travelling by air: 645 yd, cruise z 441 (start z 299, target z 252), capability 494
Bot 'Everard' landed at -7036,-2552,252 (0 yd from the target), ground z 252
### Non-journal mount kept
Candidate chosen by DB2: Magic Broom, spell 47977 (`wowdb2 find SpellName --where "Name=Magic Broom"`); `wowdb2 find Mount --where SourceSpellID=47977` -> 0 matches (458 -> 1 match, Brown Horse). The console has no `.aura` (a console command has no selection), so the aura was staged
through the DB: Everard logged out, `update character_aura / character_aura_effect set spell=47977 where guid=10 and spell=130092`, `bots login Everard`.
After 75 s (MOUNT_CHECK_INTERVAL_MS is 10 s, so 7 intervals) and saveall: character_aura holds 47977, character_aura_effect (47977, index 0, amount 227) -> aura restored as aura 78; Bots.log gained 41 lines, none "dismounted from" for Everard after the login (only the line 379 above).
Not proven: that 47977's effect is aura type 78 from SpellEffect (the SpellID parent column is not exposed by wowdb2); the restored amount 227 is a mount capability id, consistent with it.
0 ASSERT / 0 SIGSEGV (`observe airprice474d logs --grep "ASSERT|SIGSEGV" --match count` -> 0 ASSERT, 0 SIGSEGV).
Also seen: Trailbot and Hadrian (saved 458) were dismounted at login, same line shape.
