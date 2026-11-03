# party869 - party Refreshment Table / Soulwell at an LFG run's first gather

Slice `slice-i869`, Ruby Life Pools (LFG 2361, map 2521), party at level 50: Cayden (DK, tank), Agdem
(shaman, healer), Waylen (mage, guid 16), Yves (warlock, guid 17), Elrond (DH). Raw logs: `RAW-WINDOWS.md`.

## Step 0 (no world migration; diagnostic build with a temporary `GameObject::Use` log, reverted)
- `Bot 'Yves' placed: Soulwell (go 303148)` / `Bot 'Waylen' placed: Refreshment Table (go 233282)`.
- Owner's own Soulwell use: `I869DIAG go 303148 user Yves spell 34130 castResult 0` (cast succeeded) and
  `Bot 'Yves' used 303148 (owner 'Yves', use spell 34130) 4.0 s ago and carries no item 5512` - 34130 is unscripted.
- Every non-owner use stopped before the cast: `I869DIAG go 233282 user Agdem party check failed (owner
  0000000000000000, group 1)` - `WorldObject::GetCharmerOrOwnerOrOwnGUID()` answers an empty guid for an
  uncharmed player (inverted test since upstream 4ba5e27055); fixed at the `GameObject::Use` call site.

## Step 1 (binary 3dcd161c8a, the migrations applied; run resumed in the instance after the restart)
- Bots.log 398 entry settle over; 452 `Waylen' placed: Refreshment Table (go 233282)`; 453 `Yves' placed:
  Soulwell (go 303148)`; 454-458 `took: item 5512 x1 from 303148 (owner 'Yves')` for Yves, Elrond, Cayden,
  Agdem, Waylen; 3886 pull 1; pulls 2-4 at 6332/15905/22113; 0 `placed:` lines after 3886.
- The buns: every member already carried 20 x 113509 from the previous boot's run (binary built from the
  same source, banner `2e43d2b413+`): its Bots.log 450 `Waylen' placed: Refreshment Table`, 451-456
  `took: item 113509 x20 from 233282 (owner 'Waylen')` for Elrond, Yves, Cayden, Agdem. A member that carries
  the object's item does not take, so the clean-rev run has no bun take (acceptance row 4).
- Oracle (item_instance): before step 0 only Waylen carried 113509 (18) and nobody 5512; after: Cayden,
  Agdem, Yves, Elrond 113509 x20 and all five 5512 x1.
- Conjured Mana Bun 113509 (use spell 167152: aura 20 OBS_MOD_HEALTH + aura 21 OBS_MOD_POWER mana)
  classifies as Food | Drink in `BotConsumables::Classify`.
