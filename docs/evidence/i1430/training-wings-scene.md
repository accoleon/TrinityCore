# Training Wings 70061 - scene spec from video

Source: retail gameplay video https://www.youtube.com/watch?v=3S7yf8rQ0IM (209.6 s, whole quest), fetched with
`tools/video-recon/video-recon fetch --name training-wings`. Read from frames (ffmpeg, 1 frame / 6 s contact sheets and
full frames at 30, 40, 50, 100, 160, 166, 172 s); the quest has little speech, so the speech/OCR pipeline adds nothing
to the vehicle questions below.

## Media manifest (untracked)

| url | file | sha256 | duration (s) | section |
|---|---|---|---|---|
| https://www.youtube.com/watch?v=3S7yf8rQ0IM | /home/accoleon/wowmidnight-runtime/reference-media/training-wings-3S7yf8rQ0IM.mp4 | 537ab25ac9e78fccba1dabffbb660c9e496c00bd8d9d2e0855aa38575787bbb1 | 209.6 | whole |

## Timeline

| t (s) | what the video shows |
|---|---|
| 0-25 | Quest accepted from Amella ("What do you mean, the whelplings do not want to fly?"); the player walks down to the training platform (z ~125) where the Ruby Whelplings 193979 and a Ruby Tender stand. |
| ~30-40 | The player clicks a Ruby Whelpling: "1/1 Ruby Whelpling chosen". The camera moves to a red whelp; the player model is no longer visible. |
| 40-160 | The player flies the whelp up and around the Ruby Lifeshrine's tower interior (walls, ledges, planters up to the top rim). |
| ~160 | Last objective done: tracker shows "Ready for turn-in"; Amella: "You have instructed this young one well, adventurer. As they grow and prosper, so shall the shrine." |
| 160-170 | The whelp is still the player's vehicle and flies back up/out to the training platform. |
| ~172 | The player stands on the training platform again, the whelp beside them (out of the vehicle); they walk up the stairs to turn in. |

## Vehicle

- **Seat**: the player rides and is hidden - the player frame becomes "Ruby Whelpling" (989 hp, 7,196 mana) with the
  player's own frame as a small passenger sub-frame; the character model is not drawn on the whelp. The seat controls
  the whelp (the player steers it) and shows the vehicle action bar with the leave-vehicle button.
- **Camera**: third-person, close behind/above the small whelp.
- **Flight**: free flight in three dimensions at the height of the targets (wall ledges ~160-230, Pupstingers hovering
  225-292); never lands during the quest.
- **Action bar** (vehicle bar, left to right): 1 Burning Bark (fire icon), 2 Speed of Flight (red wing icon), 3 Call of
  Life (green, 6 s cooldown visible at 50 s).

## Targets and spells

| objective | what the player uses |
|---|---|
| Agitated Weedling 193994 x12 (plants on the walls and ledges) | Burning Bark at close range (cone + missile), Call of Life (cone DoT) on groups |
| Intrusive Pupstinger 194142 x6 (hovering in the air) | Burning Bark |
| Relentless Gust 194159 x1 (a wind elemental on a wall platform) | Call of Life then Burning Bark (target frame "Relentless Gust" at 50 s with Call of Life casting) |

Order seen: the Gust is engaged early (0/12 Weedlings at 50 s), then Weedlings and Pupstingers mixed as they come;
the tracker counts each independently.

## Ending

The quest completes in the air; the whelp then returns to the training platform and the player is set down there
(t ~170), then walks to the turn-in. No cinematic or teleport.

## Chosen data

- Vehicle.db2 row **7745** for creature 186771 (chosen, not sourced - VehicleId is server-only): one seat (VehicleSeat
  22791: CAN_CONTROL, HIDE_PASSENGER, DISABLE_GRAVITY, CAN_ENTER_OR_EXIT, CAN_CAST), pitching allowed (-90..90 degrees),
  seat zoom 3-12; unused by any creature in the world DB.
- Flight: `creature_template_difficulty.StaticFlags1` FLOATING (0x20000000) for 186771 (this core's flight flag; the
  `creature_template_movement` table has no flight column).
- Bar: `creature_template_spell` 186771 index 0 Burning Bark 382778, 1 Speed of Flight 383137 (the red-wing icon
  2103883; 383437/383438 carry other icons, 397214 is a later copy), 2 Call of Life 383133.
- Seat on summon: `summon_properties_addon` (6048, 3 = SeatNumber) so Summon Ruby Whelp 382681 seats its caster in
  seat 0.
