# Raid finder wing 1 speech: 25-bot Soulcoilers run (stage 3470-raid-finder-nekzali.stage)

Source: Server.log lines `conversation <id> (line <head>) plays at ...` and `says creature_text group N`, `t=` is game time in ms.
No headless client was in the raid: the evidence is the server's conversation creation / SendChat call, not a client chat read.
Retail times are from docs/reference/venomous-abyss-lfr-wing1.md (video seconds). Pull-relative = seconds after Nek'zali's pull.

| line | trigger in the script | retail (pull-rel.) | slice run (pull-rel.) |
|---|---|---|---|
| 93994 Orweyna/Zul'jarra | first player enters (LFR wing 3316 only) | before 0:00 | entry |
| 94001 | 2 s after the entrance arch opens (both entrance Juggernauts dead), Zul'jarra source | 0:18 | +63 s after entry (travel-bound) |
| 92663 / 92665 / 92666 | first player within 90 yd of Nek'zali, then +11.4 s, +19.1 s | 0:31 / 0:43 / 0:50 (+11.4, +19.1 s) | +0 / +11.4 / +19.1 s (t=101136/112537/120244) |
| 92673 | JustEngagedWith | 0:59 (0) | 0 (t=166227) |
| 310491 group 0 | first Soulcoil Ignition cast | +3 | +3.0 |
| 91742 | first Essence Rend | +16 | +15.0 |
| 93213 (Furious/Enraged/Restless Amani) | first Stage One Restless Amani cast | +39 | played in the first run; not in the second (she reached 50% at +47 s, before the +40 s cast) |
| 313238 group 1 | second Soulcoil Ignition | +76 | not reached (Intermission began at +47 s: the raid kills her faster than the retail raid) |
| 92940 / 97721 | Soul Transfer (Echoes of Jawae summoned); Jawae answer +2 s | +91 / +93 | +47.3 / +49.3 (HP-driven) |
| 92968 | Stage Two start (Uncoiling) | Intermission +76 | Intermission +57.4 (Echo kill speed) |
| 313229 group 2 | Stage Two +8 s | +8 | +8.0 |
| 312996 group 4 | first Stage Two Restless Amani rise (cast +22.5 s, +10.5 s) | +33 | +33.0 |
| 313227 group 3 | JustDied | 289 s video | kill |
| 94003 Zul'jarra | 1 s after the kill | +1 | +1.0 |
| 97054 Orweyna/Zul'jarra | first player past x 540 after the kill | kill +121 s | kill +174 s |

Death line: 313227 (no ConversationLine row, Nek'zali's broadcast_text block 312407-313238, SoundKit 345143/345144);
316961 is the head of ConversationLine chain 94639 -> 94640, a different scene.
Actors: every conversation actor is the conversation's own object (conversation_actors NoActorObject=1). Orweyna uses
creature 259414 (not verified against retail); Summoner Jawae 263473; Amani spirits 263972-263974.
The Blood Altar door is not implemented in this tree, so the Pit of Fangs line triggers on position (instance script PitOfFangsEntryX).
Entry Say(0, 312348) is removed on every difficulty (it is 94004's third line, not an entry line); Normal's 94004 at the Pit of Fangs is not wired.
