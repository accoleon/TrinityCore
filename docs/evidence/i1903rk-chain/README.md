# What an expected chain cast costs, and a member that stays by the caster on the carry (Den of Nalorakk +21)

Wave: 12 parties of `set.stage` (8 on route `blood`, 4 on 24953478) on code ae963db2fd1f, each played to 480 s. **It fails the check**: the second
Mystic of `blood` comes to the tank too late, and one party never met a Mystic.

| check | asked | wave |
|---|---|---|
| orders for an expected Arc Lightning 1297778 under 0.8 | none | 0 of 83, median 2.65 (before: 46 of 235, median 0.88) |
| Arc Lightning completed, any distance | 2 % at most | 1 of 75 begun (1.3 %) |
| Lightning Bolt 1246687 completed in the gathers | at most the logs' 26 % | 26 of 242 (10.7 %) |
| seconds until a Mystic is within 10 yd of the tank | 1.33 times the logs | `blood`'s second 9.4 s (before 13.05), logs 1.0 s |
| keys without a death in the window | 11 of 12 | 11 of 12, but instance 3 stood still: 10 of the 11 that played it |

## Cause (`tables/cost-before.txt`, `tables/arc-before.txt`; five archives, 282 begun, 14 completed)

- **In the timeline**: no expected order cost 0.3. The projection spreads a cast at a random member over them (four times a quarter) and names no jump,
  so the cast cost one hit: 0.88. The completed ones that struck took 0.78 to 2.75, median about 2.1.
- **Beyond the timeline**: the cost is 0.3 there and the need is dropped before an order exists. Read in the code; no archive shows a dropped need.
- **Two jumps, not three**: `ChainTargets` 3 counts the first member; 10 of the 11 completed casts that struck anyone struck three.
  The cast goes to a random member other than the top of its threat (SmartAI target 6), not to its victim.
- The other casts are priced above what they did: Earth Bolt 0.50 against 0.21, Lightning Bolt 0.53 against 0.17, 1235829 1.84 against 1.37.
  Completed casts that struck nobody are counted as 0 there.

## Change

- An expected cast costs its hit on the member it is thrown at plus one mean hit for each jump, each scaled by the effect's amplitude, no hit above a
  whole health (`BotKickPlan::ChainHealths`). Beyond the timeline the same holds for a single target.
- While the tank draws or brings the pack back, one member with a ready interrupt goes to a caster left 20 yd or more behind whose grave cast is due within
  8 s, if its place there is in the healer's reach (`BotPullChainOrders::ToCaster`, row `member_to_caster`).

`OpenHealFirst` is unchanged: a chain cast costs under three members' health, so an open heal or control goes first. Unit case only: no Healing Breeze and
no Frigid Roar was begun in the wave. Three members in lethal danger can still put the cost above three (highest order 4.49).

## The carry (`tables/stayers-wave.txt`)

18 times a member was sent. Of the casts that followed 13 were interrupted, 4 rows ended without an interrupt (three of them instance 8's Mystic), 1 had none in 12 s.
The one completed Arc Lightning is instance 8, 307 s: the Arms Warrior stood 5 yd from the Mystic at 296 s and left at about
297.5 s, when the healer, running on with the tank, came out of reach of it (49 yd at 298 s). That the rule sent it away for this is read from the distances,
no row names it. The cast struck nobody.

## Open

- **The second Mystic of `blood`.** One trace (instance 1): engaged with the first one, 37 yd from the stand; the tank turned to it 2.3 s after the stand
  and took 7 s in short steps with the pack. In three of the seven logs (23351536, 26019547, 26582959) both are fought
  halfway between their places. The logs' second counts from the Mystic's first logged event, which can lie after its pull.
- **Instance 3** never pulled the second gather: the Shroud passage before pull 32 ended `too_long` after 45 s, then the pull ended `no_way` again and again.
- **24953478 at Loa Speaker Nanea, after the window**: 31 deaths in 4 keys, most by Volatile Flames 1309931. No order of this change was given there. `blood`'s seven
  keys passed her without a death. Cause not looked for.
- A member can be sent on a walk it cannot make in time (86 yd, instance 8, 297.5 s).
- The heal projection still names no jumps for a cast at a random member (`IncomingShare`); left as it is, nothing measured.

The parties entered one after another, about 51 s apart, so the first keys ran while the last were grouped; all 60 bots were made and geared before.
