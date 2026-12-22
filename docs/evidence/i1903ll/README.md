# i1903ll: melee swings on members other than the tank, Den of Nalorakk +24

Offline on stored archives (`RAW-WINDOWS.md`), from the key's start to The Hoardmonger's pull. Readers in `readers/`, tables in `out/`.
No wave was run: the corrections compile, boot and pass their unit test; **their effect on swings, deaths and damage is not measured.**

## Swings (`count.txt`, `logs.txt`)

| | parties | landed on such members a minute | on the tank a minute |
|---|---|---|---|
| seven +24 logs | 7 | 0.11 (3 swings; five of the seven had none) | 49 to 112 |
| i1903jx party run 12 | 6 | 0.35 | 21.8 |
| i1903kp base wave | 8 | 0.40 | 26.8 |
| i1903kp corrected waves (runs 5, 6, 7) | 24 | 0.43, 0.44, 0.55 | 24 to 26 |
| i1903ks (Blood, Holy, Arms, Elemental, Subtlety) | 6 | 1.22 | 24.9 |

## Causes (`cause.txt`; `cause.py` names the rules, first that holds)

| cause | earlier group, 263 swings | before a first death, 52 | i1903ks, 89 | before a first death, 18 |
|---|---|---|---|---|
| the tank had not struck the creature | 150 (57 %) | **48** | 41 (46 %) | **18** |
| under 4 s after the tank's first strike of it | 42 (16 %) | 2 | 2 | 0 |
| the tank was dead | 40 (15 %) | 0 | 37 (42 %) | 0 |
| the member's threat over the tank's (estimate) | 14 (5 %) | 0 | 0 | 0 |
| tank over 10 yd away or 3 s without a strike | 11 (4 %) | 1 | 7 | 0 |
| other | 6 (2 %) | 1 | 2 | 0 |

The creatures are Thornclaw Gatherer 241813 first, then Keen-Eyed Striker, Spirit of Hunger and Earthwhisper Tender. No fixate, no taunt of a
member and no threat drop was found among the swings before first deaths. A damage dealer passing a tank that holds the creature is 5 percent.

Of the 151 larger swings (0.1 M and more, `first-touch.txt`) by a creature the tank had not struck, counted over the earlier group:

- **49: the stand's tagger drew it** (Outlaw's Pistol Shot; the Arms Warrior's Heroic Throw in i1903ks, all of its swings before a first death).
  The rogue cast Tricks of the Trade only after its last tag. In both logs of the same group the Outlaw draws the same creatures with Pistol Shot, Tricks cast 14
  to 24 s before (`draws.txt`), the tank strikes them 2 to 13 s later, and no swing goes at the rogue. In the log of i1903ks's group no member draws.
- **43: the tank walked into a pack, a damage dealer struck it first.** The creatures list the tank at 0 threat; the Arms Warrior's Charge goes out in the
  tick it picks the target, its item procs (1310088, 1310209, 1286970) strike all three, and two of them swing at it 1.0 s later. Dealers strike 0.1 to 0.5 s
  after such a pull (median a wave), the tank 0.4 to 1.0 s. In the logs the tank leads by 1.0 to 5.8 s (median a log).
  The wait for the tank's first hit was skipped whenever the enemy attacked a member, the tank included.
- 43: a dealer struck it first while the tank fought others. 16: nobody had struck it.
- The Brewmaster's Keg Smash, ready in nearly all such pulls, went out 2 to 6 s late in half of them: its rows wait for the Celestial Infusion filler.

## Corrections

| what | where | shows in the run as |
|---|---|---|
| a damage dealer waits for the tank's first strike while more than half of the creatures on the tank within 10 yd of its target have no threat from it, at most `Bot.Assist.WaitForAttack` (3 s) | `BotAssistRules::WaitsForTankStrike`, `BotAI::AssistHoldsForThreat` | `Combat.target.threat_hold` `what` = `hold_tank_strike` (`unstruck`, `pack`) |
| the tagger casts its threat redirect on the tank before its first tag | `BotPullChainOrders::RedirectToTank` | `Group.pull.chain` `result` = `tag_redirect`; `tag_cast` with `redirected` true |
| only a member with a ranged tag and a threat redirect draws; else the puller does | `BotPullApproachOrders.cpp`, the tagger's choice | no `tag` rows in a party without one |
| Keg Smash first at creatures the tank has not struck, outside the gather too | `268_brewmaster.dsl`, the generated migration | `Combat.rotation.cast_verified` of 121253 within 1 s of `Group.pull.engaged` |

Expected cost: up to about a second of the dealers' damage at a pull the tank walked into. The party's damage has to be compared in the next run.
The third row changes i1903ks's group: its tank takes the two Gatherers the Arms Warrior drew.

## The core's threat (`mult.txt`, `redirect.txt`)

- Blood: 137008 carries MOD_THREAT 950 percent in DB2 (10.5 times). A single strike after a reset gives 10.51. Brewmaster: 10.47. The low quartiles of
  `mult.txt` all follow a death of the tank, which clears its threat. The Blood rows need nothing for threat: the tank's first strike lands at 0.0 s.
- Taunts: Dark Command 56222, Provoke 116189 and Torment 185245 carry effect 114 and MOD_TAUNT 800; `EffectTaunt` matches the highest threat and `AddThreat`
  reads the 800 percent.
- Tricks of the Trade: a rogue that cast it before its first strike has 0.0 threat a damage at 0 to 30 s and later; one that did not has up to 1.05.

## What remains

- The tank dead: 15 and 42 percent. The creatures go to the others; the cause is the tank's death, not threat.
- Under 4 s after the tank's first strike: 16 percent. Many are swings of a creature that a dealer's first strike had already turned; the wait covers those.
- Fresh creatures that arrive one by one at a held pack are not waited for (it would hold the whole party).
- Threat passed on an Earthwhisper Tender 40 to 50 yd from the tank (party run 12): the ceiling does not hold a dealer off a creature the tank does not hold.
