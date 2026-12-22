# Kick orders that are not pressed (item 1903)

Causes traced on the stored archives i1903jx, i1903kd, i1903ks, i1903kg, i1903ki, i1903kq (`tables/orders-before.md`, `tables/causes-before.md`),
corrections on top of d6ad1d2580a. The final tree (02ed978f777) has no party run: only its build, boot and the `[botkick]` unit tests.

## Before

| archive | orders bound to a cast | pressed | finished with an order | finished with none |
|---|---|---|---|---|
| i1903kd | 1385 | 1160 | 24 (15.2 M, 8 deaths) | 201 (60 M, 10 deaths) |
| i1903jx | 1753 | 1408 | 35 | 138 (34.5 M, 0 deaths) |
| i1903ks | 487 | 405 | 8 | 92 (26.3 M, 16 deaths) |

Most unpressed orders were handed on, or their cast was stopped or ended. In i1903kd 9.3 M damage and 7 deaths of the 24 finished casts are
one cause: a stop order (Storm Bolt, Blind, Kidney Shot) took the kick order away and was never cast. Casts with no order: every member
was out of reach (25 to 60 yd, mostly the tank's first pull), on cooldown or dead.

## Causes and corrections

| cause | correction | shown by |
|---|---|---|
| a stop order cancels the kick order, then is not cast: another global cooldown runs, the opening rule refuses it, its target is out of reach | the kick order stays; the stop counts the running global cooldown, holds the rotation (`StopHoldsRotation`), passes the opening rule, is dropped when out of reach and given to another member when refused | `stop_order` followed by `stop_cast` (`after_ms`); `stop_dropped` with its `why` |
| the kick waits for the rotation's row and its gates | the order presses it (`PressOrderedKick`) | kick `order` fired; `kick_blocked` with `why` |
| its bot cannot press or walk, the order stays till the deadline | noted on the order (`KickFields::Blocked`), handed to another kicker or a stop | `kick_blocked`, then an `order` that `replaces` it |
| one interrupt, two orders | an open cast cancels the predicted order it takes the interrupt of; the costlier cast goes first | `order` cancelled / other_order beside the new one |
| the predicted cast's kicker is away as it opens | handed on before it opens | `order` with `replaces`, `cast_id` 0 |
| the caster escort holds the feet of a member that steps in | the escort yields to the open order | no `kick_step_in` that ends refused / range beside `UpdateCasterEscort` |
| rooted, or a boon, gate or hold keeps the member | no step-in, refused busy at once | `order` refused / busy |
| the floor breaks on the kicker's side of the caster | the next sides are tried (`BotFloor::StepBeside`) | fewer `kick_step_refused` / other_part |
| sight read from the kicker, the core reads it from the caster | read as the core reads it | no `not_cast` / out_of_sight on an ordered kick |
| a kick in the cast's first milliseconds while the kicker moves: the caster casts again sooner | the hold (up to 1.5 s) also while the reach lasts, 250 ms at least | kick time after `enemy_cast_begin` |
| a grave cast (0.8 of a member's health or more) out of the step-in's reach | 20 yd for a melee dealer, 10 yd for the tank | `kick_step_in` `distance` |
| Capacitor Totem never stunned (0 of 25 stops in the archives): a script row kept it from its spell | 2026_12_22_85; the stop counts 2.1 s | `stop_cast` 192058, then the casts under it end |
| Wind Shear is kept for far casters, the Elemental Shaman kicks 0.60 a minute | kept only while a caster stands where nothing else reaches; else by interrupt time spent | landed kicks a minute by member |

## Seven +24 logs (`tables/reference-interrupts.md`)

Finished of the interruptible casts: Arc Lightning 0 of 78, Winter's Shroud 0 of 156, Healing Breeze 3 of 127, Earth Bolt 23 of 391, Frigid Roar
16 of 232, the Lightning Bolts 20 of 265. The median interrupt comes 1.1 to 2.0 s after the cast's start. The tanks interrupt 0.9 to 1.35 a minute, the
damage dealers 0.6 to 1.7, Restoration Shamans 0.15 to 0.55. Our order by cost (Winter's Shroud, Arc Lightning and Healing Breeze highest) agrees; no
priority was changed.

## Waves run before the waves were called off

Four parties each from the Sentinel of Winter's spot. They are no verdict on the final tree.

| | base d6ad1d2580a | first correction 2fa4f9978d1 |
|---|---|---|
| kickable casts / finished | 339 / 37 | 305 / 41 |
| orders / pressed | 322 / 267 | 267 / 222 |
| finished with an order / with none | 5 / 32 | 5 / 36 |
| Arc Lightning finished, deaths by it | 3, 1 | 5, 4 |
| stop orders of Storm Bolt never cast (the cast had ended, or a gate) | 5 of 11 | 4 of 21 |

The first correction did not lower the finished casts: one party wiped at the Mystics, and moving kickers pressed at once (a tenth of the kicks within
10 ms of the cast's start, 363 ms on the base). The hold on the move, the hand-over of predicted casts, the totem and the step round the caster came after
it. A third wave was ended after 15 casts; its earliest tenth of kicks came at 253 ms.

## Open

- A Mystic near (4763, -4870) and (4747, -4883) on the ramp stood where no member had sight or floor to it; its height against the ramp was not read.
- The two first Lightning Bolts of each pull finish: the tank pulls from 30 yd, the others stand 50 yd behind.
