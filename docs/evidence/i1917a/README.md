# Bot.ClientlessReceivers: client-only work skipped for socket-less bot receivers

Profile: the frame-pointer profile of ~1000 bots, `$RUNTIME_ROOT/evidence/i1869d/perf-fp-breakdown/script.txt.zst`
(40509 samples). `union.py <script.txt>` prints the shares below; `call.py <script.txt> callers|kids <frame> <depth>`
the caller/callee splits.

## Inventory (share of all samples, inclusive)

| path | share | client-only for a socket-less receiver? | change |
|---|---|---|---|
| Creature-side `CanSeeOrDetect` in relocation (`CreatureUnitRelocationWorker` -> `MoveInLineOfSight_Safe`/`TriggerAlert`), inlined into `Cell::VisitCircle` under `DelayedUnitRelocation` | 3.08% | no: creature aggro | kept |
| Unit visibility set (`Player::UpdateVisibilityOf` on creatures/players: `CanSeeOrDetect` 1.16%, `HaveAtClient` find 0.30%, `CanDetect` 0.16%) | 1.43% | no: read by gameplay (below) | kept, packets skipped |
| Broadcast delivery (`SendMessageToSet*`, `SendCombatLogMessage`: `MessageDistDeliverer` + `HaveAtClient` 0.57%) | 0.88% | yes | skipped |
| Non-unit visibility (`UpdateVisibilityOf<AreaTrigger>`, `<GameObject>`, ...) | 0.36% | yes | skipped |
| `Map::SendObjectUpdates` (`WorldObjectChangeAccumulator` -> `BuildFieldsUpdate` per receiver) | 0.36% | yes | skipped |
| Create/out-of-range blocks and initial packets for units | 0.12% | yes | skipped |
| `MonsterMove` build in `MoveSplineInit::Launch` | 0.10% | yes | skipped on a map with no client |
| `UpdateVisibleObjectInteractions`, `SendQuestGiverStatusMultiple` | 0.01% | yes | skipped |
| Union of the skipped rows (upper bound: every receiver clientless, no client on the map) | 1.81% | | |

Packet builders in callers (`Spell::SendSpellGo` 0.11%, `Unit::SendPeriodicAuraLog` 0.08%, ...) still build their
packet; only its delivery is skipped.

## Receiver predicate

`WorldSession::DropsPackets()` = bot session and no realm socket: the exact condition `WorldSession::SendPacket`
returns on before anything is written or handed to `ScriptMgr::OnPacketSend`. A self-bot keeps its client's
socket, so it is never clientless. A socket-less bot session never gains a socket (a client logging into the
character gets a new session and a new Player, whose visibility set starts empty). `IsClientlessReceiver()` =
`Bot.ClientlessReceivers` (relaxed atomic set by `BotConfig::Load`) and `DropsPackets()`.

Map gate: `Map::_hasClientPlayer` is recomputed at each `Map::Update` (any player whose session keeps packets)
and set by `AddPlayerToMap` for such a player before `SendInitSelf`; a player that leaves or loses its socket
leaves it true until the next update (the safe direction). `NeedsBroadcast()` = key off or the flag.

## Equivalence per skipped path

- **Broadcast delivery** (`MessageDistDeliverer`, `MessageDistDelivererToHostile`): every sender functor
  (`PacketSenderRef`, `PacketSenderOwning`, `CombatLogSender`, `LocalizedDo`, the vignette, achievement and quest
  giver lambdas, `ValuesUpdateForPlayerWithMaskSender`) takes a `Player const*` and only sends packets to it. For a
  clientless receiver the send is dropped, so skipping before `HaveAtClient` changes nothing. With no client on
  the map, every receiver the visit can reach (map players, their shared-vision viewers, dynamic-object casters,
  all on the same map) is clientless, so the whole visit is skipped; the self-send of `Player::SendMessageToSet*`
  still runs before the gate. `Cell::VisitWorldObjects` never loads grids (`NoCreate`), so skipping it skips no
  side effect.
- **Object updates**: `BuildFieldsUpdate` only appends to the receiver's `UpdateData`; `BuildUpdateChangesMask` and
  `ClearUpdateMask` still run, so the object's change state is identical. Item (owner) and Transport (map
  players) updates skip clientless receivers the same way.
- **MonsterMove in Launch**: the spline (`move_spline.Initialize`), movement flags, `PendingDoorCut::NoteLaunch`
  and the returned duration are unchanged; only the packet build and its broadcast are skipped.
- **Unit visibility set**: kept exact, including `BeforeVisibilityDestroy` (a pet leaving its owner's visibility
  is removed). Skipped: the create/out-of-range/destroy blocks, `SendUpdateToPlayer`, `SendInitialVisiblePackets`
  (auras for the target, the target's attack start re-broadcast, vignette) - packets only.
- **Non-unit visibility set**: no gameplay reader. Every `HaveAtClient`/`m_clientGUIDs` reader was checked:
  `WorldObject::CanSeeOrDetect` (vehicle base: a unit), `HandleSendPingUnit` (target: a unit), `BeforeVisibilityDestroy`
  (pet: a unit); the rest build packets (`MessageDistDeliverer`, `WorldObjectChangeAccumulator`,
  `SendUpdateToPlayer`, `DestroyForNearbyPlayers`, `UpdateTriggerVisibility`, `SendQuestGiverStatusMultiple`,
  `UpdateVisibleObjectInteractions`, `Unit::SetOwnerGUID`, `Group` member fields, `Map::SendInitSelf` passengers,
  `HandleObjectUpdateFailed/Rescued`) or print debug output (`BotCommands`). A clientless receiver erases a
  non-unit entry it meets, so switching the key on drains old entries.
- **Quest giver status / interactions**: both functions only build and send packets to the receiver itself.

## Switching at runtime

- On: clientless receivers stop building packets; their unit set stays exact; non-unit entries drain on the
  next visibility pass. Real clients are never clientless and their maps keep `NeedsBroadcast`.
- Off: every path builds again; a bot's non-unit entries come back on its next relocation (their create blocks
  are dropped by the socket-less session as before). A client entering a map that skipped broadcasts sets the map
  flag before its first packet and receives full create blocks (values, movement spline, auras through
  `SendInitialVisiblePackets`) from its own visibility pass, so no skipped delta is missing.

## Not skipped (gameplay)

`CreatureUnitRelocationWorker` (aggro and alert), `PlayerRelocationNotifier`/`CreatureRelocationNotifier` iteration,
the unit visibility set, `VisibleChangesNotifier` on units, packet builders in spell/aura/combat callers.
