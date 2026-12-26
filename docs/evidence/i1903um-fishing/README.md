# Den of Nalorakk: an offering counts when its gathering ends

Fourteen parties at once from the entrance to second 400: nine of route `log-22980036` (ra-ri) and three of `blood` (sa-sc) at +21, two of `log-23351536` (ta, tb) at +20.
"Before" is `i1903ub-offerings` (4e1c556b0b5); this branch also holds the three newer commits of `bots` up to 3b9d96aabfd, so a difference is not the correction's alone.

**Result: fail.** The use of all three kinds is right and nobody died; the boss is later than asked and three checks of the route are missed.

| check | result |
|---|---|
| counted at the end of the use, a broken one counts nothing | yes: 27 pool clicks, 25 fish, 2 broken off (`tables/uses.txt`) |
| boss at 260 s or earlier, new route, median | no: 280 s (250-371), before 238; 4 of 9 within 260 |
| the same on `blood` | yes: 246 s (228, 246, 303), before 233 |
| (`log-23351536`) | 255 and 289 s, before 308 median |
| nobody waits idle | no: rd and ri stand 40 to 60 s for the sixth offering |
| no creature off the route, 8 of 9 | no: 7 of 9 (rd, ri; `tables/offroute.txt`) |
| no wipe, 13 of 14 without a death, none on an errand | yes: no death in 14 (`tables/errands.txt`) |

World update, from the first second: median 2 ms, p95 45, longest 176 (`tables/world-tick.txt`, one sample every 6 s).

## How the game counts it

| kind | click | length | in combat | in a form | gives |
|---|---|---|---|---|---|
| Berry Bush | Gather Berries 1239001, 5 yd | 3 s cast | yes | yes | 1 |
| Barrel of Apples | Gather Apples 1239300, 5 yd, target the gameobject | 3 s cast | yes | yes | 1 |
| Salmon Pool | Fishing 1239040 / 1239227, 10 yd | channel, 22 s at most | **no** | **no** | 1 |

- Fishing has the flags of the ordinary Fishing cast 131476 (InterruptFlags 63, ChannelInterruptFlags 15534) and summons the same bobber, gameobject 35591: damage, moving, any other
  cast, attacking or using something ends it. Its first attribute word (wowdb2 prints it as `Attributes1`) holds 0x10000000 (not in combat) and 0x00010000 (not shapeshifted).
- Carrying Supplies 1239428 lands 3.0 s after the begin of every berry and apple cast that holds it (`tables/log-supplies.txt`), one for each. Fishers get no such row, so a pool is dated by the stay.
- Stays at a pool with positions (`tables/log-stays.txt`), shortest to longest reading: 17-19 s, 13-18, 9-14, 9-14, 8-12, 7-10; a seventh has an open end. They stand 1 to 10 yd from it, cast nothing
  and do no damage. Two of them fish while the party fights elsewhere. Damage in the stays: only periodic ticks on one Mage. No stay shows a stop and a second try.
- Who goes: Subtlety three times, Outlaw, Arcane, Frost Death Knight, Restoration Shaman once each; in log 22980036, inferred from way and silence, Arms and Elemental. Never the tank.

**Assumptions.** The bite is drawn evenly between 7 and 18 s, from those seven stays. A player need not click the bobber here: the fish is counted at the bite. Whether periodic damage breaks the channel
in the game is open (the core breaks it).

## Changes

1. Script: berries count in the cast's `AfterCast`, apples when the cast hits the gameobject, a pool at the bite. The click counts nothing. The old script also counted clicks the core refused:
   in combat, in Ghost Wolf, or at a barrel from more than 5 yd. The set before leaned on those.
2. A use is held to its end and is over when its own spawn is spent (another member's count ended it before). A broken one frees the spawn and is given again.
3. The use's length counts in the share of the errands. A use refused in combat goes to a member out of the lasting fight, and first while the spawns usable in combat are not enough.
4. A member leaves a form that refuses the click, and clicks inside the click's range.
5. No errand to a spawn a pack is drawn past (15 yd) or a patrol reaches while the member stands there. A member beset out of every healer's reach breaks off.

## The two deaths of `i1903ue-plus21` (ueac 218 s, ueah 228 s)

Both Rogues had used pool 11000458 already (185.7 and 205.8 s) and were on the way back. The way lane held them for the patrol Spirit of Hunger 11000565, up to 9.7 s at a time. The Earthwhisper Tender
belonged to the pack the tank had drawn (engaged beside the pool's path at 198 s in ueah) and had the tank for its victim, but cast Earth Bolt at the Rogue; the lane counts only a creature whose victim is
the member. In ueac Feint (three times) and Cloak of Shadows were used and Cloak took two bolts; the next three did 553, 527 and 420 k to 910 k health. Vanish was not cast in the window.
Now a member on its way back from a use, shot at out of healing reach and under 75 % health, lets the patrol go. The wave had no such case, so only the unit case shows the rule.

## Waves

- wave1 (d9f46335441): pool clicks refused in combat and in Ghost Wolf, which led to changes 3 and 4. Its looser form of the patrol rule woke Spirit 11000565 in one `blood` key and wiped it; the rule was narrowed.
- wave2-host-stall: not used. The world stood 1670 ms at second 54 and 100 to 320 ms until 143 s, at a host load of 50 to 72 (the start limit had been raised to 60 from the tool's 40); all but one party lost members from second 50 on.
- wave: the same source as wave2-host-stall, host load 24 to 34 at the start, default limit. All tables are from it.

## Open

- rd and ri: with one offering left the carried pack holds all in combat, so no pool can be used, and no way to a barrel is clear (`gate.none`, all ways 0). Both fought creatures off the route at 123 to 129 s
  first. In rd a Razor Dive broke the fishing at 11.7 s. The cause of those fights was not looked into.
- Refused clicks are left at barrels: seven rows in rf, ri and sa.
