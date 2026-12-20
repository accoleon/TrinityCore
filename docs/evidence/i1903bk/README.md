# i1903bk: Orbs of Ascendance and the stop lane (item 1903)

Base: bots 3872576aea4 with the i1903bh fixes cherry-picked (c4e254a1846 Spoiled Supplies throws, 58b79c94746 mushroom soak +
bellow armor). Staging: `den-key2.stage` (i1903ai, +2, copies a, b) and `den-key5.stage` (i1903bf, +5, copies c, d), four
concurrent organic keystone runs from the first pull through The Hoardmonger. Raw windows: `RAW-WINDOWS.md`.

## Reference read

- Retail +9 DrWQRX8f2Hktv76Y#23 (the one stored Den run with Ascendant): 110 Cosmic Ascension 461904 begun, 1 completed
  (Gift on 3 creatures once), orbs live a median 2.9 s. A wave spawns 2 orbs a second over 4 s; the party answers each wave
  with area stops 3-5 s in: Capacitor Totem 106.5 + Incapacitating Roar 108.0 (all 10 Unstable Power removed at 108.1),
  Roar 169.2 + Capacitor 169.3, Capacitors 271.1/272.0 + Roar 273.5; single kicks (Mind Freeze, Wind Shear) on stragglers.
- Guides (`tools/research`: warcraft.wiki.gg, WowCarry): an orb is destroyed by an interrupt of its cast or by removing
  Unstable Power; stuns, incapacitates, fears, silences and offensive magic dispels work, damage does not. Our core:
  `Unit::SetControlled` stops the cast for stun, confuse and fear (`UNIT_STATE_CONTROLLED` -> `CastStop`), the orb AI's
  `OnSpellFailed` resolves it as a success.

## Causes found

1. The orbs were no kick need: the kick lane's needs come from the party timeline, which holds no Orb of Ascendance.
2. The dungeon open guard refused every member action on an orb: an orb is not in combat with the party, so
   `BotDungeonMgr::OpenAllowed` (kicks, single-target stops: `open_refused kind rotation`) and the area guard
   (Incapacitating Roar, Thunder Clap, Spinning Crane Kick...: `open_refused kind rotation_area target Orb of Ascendance`,
   272 refusals in one wave) treated it as an unpulled pack. Only the tank (exempt) acted on orbs.
3. The kick lane had no answer for a cast no kicker can take (`kick_unassigned` in i1903bh: Earth Bolt out_of_reach 201,
   cooldown 163, conflict 23 over 79 casts).

## Design (BotRotationMgrKick.cpp, BotDungeonMgrMoveGate.cpp)

- `AFFIX_CASTS` (caster entry + spell from XalatathBargain.h: Orb of Ascendance 229296 / Cosmic Ascension 461904) are added
  to the kick needs (danger 2) for the open casts round the party's anchor; the kick planner takes them as any cast.
- Stop orders (`BotKickBoard::Stops`, `PlanStopOrders` after the kick plan, `ExecuteStopOrder` in each bot's kick tick): an
  open cast of danger <= 4 that no kick order covers goes to a member's stun / incapacitate / fear from `StopTable` (class
  spells checked against the spell data at load: the hold aura must be MOD_STUN, MOD_CONFUSE or MOD_FEAR): single-target
  (Paralysis, Mighty Bash, Storm Bolt, Hammer of Justice, Asphyxiate, Mortal Coil, Blind) for one cast in range, area (Leg
  Sweep, Incapacitating Roar, Intimidating Shout, Capacitor Totem, Chaos Nova, Psychic Scream, Howl of Terror) for two or more;
  for affix casts the area stop may walk up to 14 yd to the spot covering most (the bot's spot, each orb, the orbs' centroid).
  The kick lane leaves the covered casts to the stop. Events `Group.controller.stop_order`, `Combat.rotation.stop_walk|stop_cast|stop_dropped`.
- `BotRotationMgr::IsAffixCaster`: the open guard and the area guard let members act on affix casters.

## Check (`orbs.check` 4/4, `kicks-stops.txt` from `slice_kicks.py`, `encounter-1..4.txt|json`)

Orbs, whole +5 runs so far (Server.log since boot): 9 waves, 88 destroyed (Cosmic Ascension interrupted), 2 finished
(Gift x1-x2 on 5 creatures once); i1903bh: every orb finished, Gift x9-x10. In the Hoardmonger windows: 85 begun, 19 kicked,
64 stopped, 2 went off (0.98; retail +9 0.99).

Per cast, first pull through The Hoardmonger (kicked+stopped / begun; begun = went off + kicked + stopped):

| cast | +2 (inst 1, 2) | +5 (inst 3, 4) | i1903bh whole runs (kicks only) | retail |
|---|---|---|---|---|
| Earth Bolt 1241214 | 52: 22 + 5 = 0.52 | 49: 20 + 9 = 0.59 | 0.56 | 52/79 = 0.66 |
| Healing Breeze 1297696 | 10: 3 + 2 = 0.50 | 12: 6 + 1 = 0.58 | 0.62 | 21/25 = 0.84 |
| Insatiable Hunger 1238801 | 5 went off, 0 | - | 0 | 17/33 = 0.52 |

The Hoardmonger (telemetry encounter; retail +2 42.5 s, +5 79.3 s from i1903bh): enc 1 inst 1 +2 33.2 s, enc 3 inst 2 +2 37.0 s,
enc 2 inst 3 +5 42.0 s, enc 4 inst 4 +5 41.3 s; 0 deaths in every pull and every run (`bots dungeon status`: 0 deaths, 4 parties).
The +5 kills are 0.53 of the retail +5 (a Pulsar run, no Cosmic Ascension haste) where i1903bh's were 0.76-0.78 with the boss
at Gift x9 (-10 % damage taken a stack); ours now carries up to 10 Cosmic Ascension stacks (+20 % haste) and no Gift.

## Still open

- Interrupt share on trash is unchanged in sum: stops take 14 Earth Bolts and 3 Healing Breezes, but the kicked share fell
  (kicks also go to orbs; a stop is planned on a cast the kick pass did not cover on that tick, which a kicker might still
  have taken). Healing Breeze stays below retail (0.54 vs 0.84): its danger rank is not above Earth Bolt's.
- Insatiable Hunger 1238801 (Starvation Effigy 245567, a channel) is never a kick need: the timeline holds no entry for it.
- The orbs spawn as 10 at once in a 10 yd ring (XalatathBargain.cpp); retail spawns 2 a second over 4 s.
- +5 Hoardmonger kill 0.53 of the stored +5 reference (a Pulsar week); an Ascendant-week reference is needed to judge it.
