# Den of Nalorakk +20: the time parties stand out of combat

Ten full keys from the entrance (`set.stage`), played to second 2000 on `bd89ed1f1fa`. Run 3 of the archive in `RAW-WINDOWS.md`. The earlier sets read here: i1903qx (ten keys), i1903qt (eight), i1903qk wave 2 (parties staged before the second boss).

| file | what |
|---|---|
| `tables/account-*.txt` | per key: seconds in combat, walking, drawing, waiting, after a death, against the log of its route |
| `tables/stops-*.txt` | the stretches of a key's clock without a creature in combat, longest first |
| `tables/idle-longest.txt` | the longest such stretch of each key: what a stall watch would read |
| `tables/keys.md`, `deaths.md`, `deaths-ready.txt`, `groups.md` | results, bosses, every death with its killer and what stood ready |
| `readers/` | `gaps.py`, `acct.py` (reads `mplus-run report --span 0 --no-give-up` output), `idle_longest.py`, `events.sh` |
| `stall-watch.patch.txt` | proposal for `tools/mplus-run`: a key without a fight for 420 s is reported as stalled |

## Causes

1. **A living boss was given up.** The guide's give-up clock knew the boss of a step linked to an encounter only; a step that names its boss by creature id was given up after 60 s without progress, and the next step led past the boss.
2. **`way round` between `trail` and `clear`.** The tank meets a creature near the end of the 40 yd looked at and takes a trail point behind it. From there the creature is out of the 40 yd, the lane lets go, and the walk meets it again.
3. **A passage closed with its pull.** A passage was due only while the pull it leads to was pending. With that pull done and its creatures alive the party walks to and fro before them.
4. **The pull waited for a damage dealer on an errand ahead of the party.** Members sent to the boss gate's spawns ran 60-160 yd toward the next pull and back while the tank stood (set qx: qb 237-292 s, qf 248-290 s).

The first three did not occur in the ten keys, before or after the change; the unit tests cover the rules, no server run shows them yet.
A pull held for a member more than 40 yd away in the first 400 s: eight times in the ten keys of i1903qx, twice in these.

## Open

- **The run back after a death goes through a passage's creatures.** The recovery leads each member alone and plays no passage: `re` 1708-1786 s (the Arms Warrior stands 45 s before the Stormbound Mystic 11000468 and is relocated after 20 s without a way) and `rc` 1863-1928 s (six deaths at the pack of the Territorial Matriarch 12195031).
- **Members come back to a wipe's creatures one by one**: `rg` 1018-1071 s, 12 deaths.
- **The healer on an errand still holds the pull**: `rd` 688-714 s.
- **The wait for a patrol before a gather**: 17-32 s for the Spirit of Hunger 11000565 (`rb` 117 s, `re` 98 s). With `wait_s 2` the draw goes and holds every half second.
- **The passage off the snow field and the wind**: 40-57 s in `rh` and `ri`, where the calm left is shorter than the passage and the party walks back to the shelter.
