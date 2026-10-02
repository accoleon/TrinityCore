# rbac313 — a client's *effective* RBAC set at login (roadmap item 313)

Slice `rbac313` (branch `slice/rbac313`, worktree `stacks/active/rbac313/tree`, created from `bots` @
`fb48ab73d92b`), headless game client, `Logger.rbac=2` on. The question item 313 inherits from
`docs/evidence/rbac303/EVIDENCE.md`: a GM-3 client appeared to hold only **10 of the 18** bot
permission ids (1000–1017) and *which* 10 appeared to change between logins. This slice settles it
with the `rbac` debug logger instead of the client's chat frame.

**Verdict in one line:** the effective set is **complete (18/18)** and **byte-identical across four
logins** — candidates (a) *link expansion incomplete* and (b) *a per-session cache that shrinks the
set* are refuted; **(c) the observation artifact is confirmed**: the logger was off (`Logger.rbac`
undefined → inherits `Logger.root=5`), and the client's chat frame shows only ~a dozen of the list's
19 lines, so "10 of 18" was two partial windows of a complete list.

## Binary / code identity with the rbac303 run

```
TrinityCore rev. fb48ab73d92b 2026-10-02 15:36:00 -0700 (bots branch) (Linux, x86_64, Release, Static)
```

Every file the phenomenon could live in is **byte-identical** between rbac303's binary (`691947ff6d`)
and this one — so this is a direct comparison, not "it was fixed since":

| path | blob at `691947ff6d` = at `fb48ab73d92b` |
|---|---|
| `src/server/game/Bots/BotCommands.cpp` | `8ec5fb82b2e4d075449fff56be33ec1fe118b2ec` |
| `src/server/game/Bots/BotRbac.h` | `e1a4a0b39843f8b3419d2e68db3e24000569c804` |
| `src/server/game/Accounts/RBAC.cpp` | `044c72d5b73860027ae9f35c0fdac1f16ce8a0fe` |
| `src/server/game/Server/WorldSession.cpp` | `ef18e623a93753c560fb338e364a0198db794af9` |
| `src/server/game/Server/WorldSocket.cpp` | `3b3b627bd7ff7493bfbb539c2ef6cf42f22c534f` |
| `src/server/game/Chat/ChatCommands/ChatCommand.cpp` | `3c6cc51ed4805a81073ef2e67d33951fb914c52d` |
| `src/server/game/Chat/ChatCommands/ChatCommandHelpers.cpp` | `4963c5ad0b63d3476e60ed82c10cd324a5b763cc` |

(`git rev-parse <rev>:<path>`; `git diff --stat 691947ff6d HEAD -- <the five game files>` is empty.)

## Setup

```bash
./stack.sh new rbac313 --with-client --bots 1
# slice config, appended next to Logger.bots (stacks/active/rbac313/configs/worldserver.conf):
#   # Item 313: RBAC debug (default inherits Logger.root=5, so the DEBUG lines are dropped).
#   Logger.rbac=2,Console Server
./dev-loop.sh --stack rbac313          # restart so the config is re-read (Appender.Server=2,2,0,/logs/Server.log,w)
./client.sh rbac313 launch --no-harness
./client.sh rbac313 enter-world
```

The shipped conf has **no** `Logger.rbac` line (`configs/worldserver.conf:4154` is `Logger.root=5,Console
Server`; `worldserver.conf.dist` has the `rbac` line commented), so `TC_LOG_DEBUG("rbac", …)` — and with
it every `RBACData::ExpandPermissions: Expanded: {…}` line — was dropped in the rbac303 run. With the
line added the DEBUG output appears at once:

```
RBACData::LoadFromDB [Id: 1 Name: 1#1]: Loading permissions
RBACData::ExpandPermissions: Expanded: 1, 2, 3, …
```

Client state before arm A: `rbac_account_permissions` empty for account 1, `rbac_default_permissions`
secId 3 → 192, `rbac_linked_permissions` id 192 → the 18 ids 1000–1017, `account_access` = (1, 3, -1).

## Arm A — clean account 1 (no `rbac_account_permissions` rows)

Two logins = **two world sockets** (`client.sh rbac313 restart` between them; a *character* logout alone
does not create a new world session — see the cache probe below). Chat: `.bots zzz` (a bogus
subcommand makes the parser answer with the `.bots` node's own subcommand list).

```
WorldSession::LoadPermissions [AccountId: 1, Name: 1#1, realmId: 1, secLevel: 3]     L3023  (login A1)
WorldSession::LoadPermissions [AccountId: 1, Name: 1#1, realmId: 1, secLevel: 3]     L4246  (login A2)
```

Granted expansion — **the same line for A1 (L3025) and A2 (L4248)** (this is the file's whole line,
prefix included; the appender writes no timestamp):

```
RBACData::ExpandPermissions: Expanded: 1, 2, 3, 4, 5, 6, 7, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 46, 47, 48, 49, 51, 52, 53, 192, 193, 194, 195, 196, 197, 198, 199, 202, 203, 204, 205, 206, 207, 208, 209, 210, 211, 212, 213, 214, 215, 216, 217, 218, 221, 222, 223, 225, 226, 227, 230, 231, 232, 233, 234, 235, 236, 237, 238, 239, 240, 241, 242, 243, 244, 245, 246, 247, 248, 249, 250, 251, 252, 253, 254, 255, 256, 257, 258, 259, 260, 261, 262, 263, 264, 265, 266, 267, 268, 269, 270, 271, 272, 273, 274, 275, 276, 277, 279, 280, 283, 284, 285, 286, 287, 288, 289, 290, 291, 292, 293, 294, 295, 296, 297, 298, 299, 300, 301, 302, 303, 304, 305, 306, 309, 310, 311, 312, 314, 315, 316, 317, 318, 319, 320, 321, 322, 323, 324, 325, 326, 327, 328, 329, 330, 331, 335, 336, 337, 339, 340, 341, 342, 343, 344, 345, 346, 347, 348, 349, 350, 351, 352, 353, 354, 355, 356, 357, 358, 359, 360, 361, 362, 363, 364, 365, 366, 367, 368, 369, 370, 371, 372, 373, 374, 375, 376, 377, 378, 379, 380, 387, 388, 389, 390, 391, 392, 393, 394, 395, 396, 397, 398, 399, 400, 401, 402, 403, 404, 405, 406, 407, 408, 409, 410, 411, 412, 413, 414, 415, 417, 418, 419, 420, 421, 422, 423, 424, 425, 426, 427, 428, 429, 430, 431, 432, 433, 434, 435, 436, 437, 438, 439, 440, 441, 442, 443, 444, 445, 446, 447, 448, 449, 450, 451, 452, 453, 454, 455, 456, 457, 458, 459, 460, 461, 462, 463, 464, 465, 466, 467, 468, 469, 470, 471, 472, 473, 474, 475, 476, 477, 478, 479, 480, 481, 482, 483, 484, 485, 486, 487, 488, 489, 490, 491, 492, 493, 494, 495, 496, 497, 498, 499, 500, 501, 502, 503, 504, 505, 506, 507, 508, 509, 510, 511, 512, 513, 514, 515, 516, 517, 518, 519, 520, 521, 522, 523, 524, 525, 526, 527, 528, 529, 530, 531, 532, 533, 534, 535, 536, 537, 538, 539, 540, 541, 542, 543, 544, 545, 547, 548, 549, 550, 551, 552, 553, 554, 555, 556, 557, 558, 559, 560, 561, 562, 563, 564, 565, 566, 567, 568, 569, 570, 571, 572, 573, 574, 575, 576, 577, 578, 579, 580, 581, 582, 583, 584, 585, 586, 587, 588, 589, 590, 591, 592, 593, 594, 595, 596, 597, 598, 599, 600, 601, 602, 603, 604, 605, 606, 607, 608, 609, 610, 611, 612, 613, 615, 616, 617, 618, 619, 620, 621, 623, 624, 625, 626, 627, 628, 629, 630, 631, 632, 633, 634, 635, 636, 637, 638, 639, 640, 641, 642, 643, 644, 645, 646, 647, 648, 649, 650, 651, 652, 653, 654, 655, 656, 657, 658, 659, 660, 661, 663, 665, 666, 667, 668, 669, 670, 671, 672, 673, 674, 675, 676, 677, 678, 679, 680, 681, 682, 683, 684, 685, 686, 687, 688, 689, 690, 691, 693, 694, 695, 696, 697, 698, 699, 701, 702, 703, 704, 707, 708, 709, 710, 711, 712, 713, 714, 715, 716, 717, 718, 719, 721, 722, 723, 724, 725, 726, 727, 728, 729, 730, 733, 734, 735, 736, 737, 738, 739, 740, 741, 742, 753, 757, 761, 762, 763, 764, 765, 766, 767, 768, 769, 770, 771, 772, 773, 774, 775, 776, 777, 778, 779, 780, 781, 782, 783, 784, 785, 786, 787, 788, 789, 790, 791, 792, 793, 794, 795, 796, 797, 798, 802, 803, 804, 805, 806, 807, 808, 809, 810, 811, 812, 813, 814, 815, 816, 817, 818, 819, 820, 821, 822, 823, 824, 825, 826, 827, 828, 829, 830, 831, 832, 833, 835, 836, 837, 838, 839, 840, 842, 843, 844, 845, 846, 847, 848, 849, 850, 851, 852, 853, 854, 855, 856, 857, 858, 859, 860, 865, 866, 868, 869, 870, 871, 872, 873, 875, 876, 877, 878, 879, 880, 881, 882, 883, 884, 885, 1000, 1001, 1002, 1003, 1004, 1005, 1006, 1007, 1008, 1009, 1010, 1011, 1012, 1013, 1014, 1015, 1016, 1017
```

Denied-set expansion — **empty** for both logins (the line has nothing after the colon):

```
RBACData::ExpandPermissions: Expanded:                                 L3026 (A1) and L4249 (A2)
```

Counts (host-side, over the whole log):

```
L3025  total_ids=699  bot_ids=18  bots=[1000,1001,1002,1003,1004,1005,1006,1007,1008,1009,1010,1011,1012,1013,1014,1015,1016,1017]
L3026  total_ids=0    bot_ids=0   bots=[]
L4248  total_ids=699  bot_ids=18  bots=[1000..1017]
L4249  total_ids=0    bot_ids=0   bots=[]
```

Effective set for A1 and A2 = granted − revoked = **699 ids, all 18 bot ids 1000–1017**.

The four account-1 granted lines in the whole run are **byte-identical** (dedup + hash prove the "no
shift" claim directly):

```
$ awk '/ExpandPermissions: Expanded: 1, 2,/{print}' Server.log | sort -u | wc -l   # 1
$ awk '/ExpandPermissions: Expanded: 1, 2,/{print}' Server.log | sha256sum
24c7fa4cbb0377ed420ac42da13f7a7e92e5f245c0ad23b0a811079ab0117f6c  -
```

### The client's own `.bots` help list, frame scrolled to the top / drained

The chat frame was enlarged and anchored so the whole reply is in one frame (default ~13 lines would
clip it):

```
/run local f=ChatFrame1; f:ClearAllPoints(); f:SetPoint("TOPLEFT",UIParent,"TOPLEFT",0,-30); f:SetHeight(400); f:ScrollToBottom()
```

A1 (login 1) — `assets/A1-bots-help-full-frame-1280x720-crop.png`; A2 (login 2) —
`assets/A2-bots-help-full-frame-1280x720-crop.png`. **Both are the same 19 entries**, in the parser's
order:

```
### USAGE: .bots
Possible subcommands:
- bots chromietime
- bots create
- bots dungeon
- bots gear
- bots goal
- bots invite
- bots list
- bots login
- bots logout
- bots lootscale
- bots position
- bots problems
- bots rotation
- bots save
- bots scaling
- bots sim ...
- bots spec
- bots strategy
- bots teleport
```

19 = every node of `botsCommandTable` (`BotCommands.cpp`) — `create, login, logout, invite, list, goal,
rotation, strategy, spec, problems, gear, teleport, position, save, chromietime, scaling, lootscale,
dungeon` plus the `sim` subtree rendered as `bots sim ...`. Compare rbac303's two partial windows: its
shot 06 is exactly entries 7–19 minus `strategy` (12 lines) and its shot 07 is the head window — two
views of one list, not a set of 10.

## Arm B — rbac303's test state: `(1,1004,granted=1,-1)` + `(1,1017,granted=0,-1)`

```sql
INSERT INTO rbac_account_permissions (accountId, permissionId, granted, realmId)
VALUES (1, 1004, 1, -1), (1, 1017, 0, -1);
```

then `client.sh rbac313 restart` → `launch` → `enter-world` (a third world socket):

```
WorldSession::LoadPermissions [AccountId: 1, Name: 1#1, realmId: 1, secLevel: 3]     L4870
RBACData::ExpandPermissions: Expanded: 1, 2, 3, … , 1017                            L4872  (granted: 699 ids, bot_ids=18 — byte-identical to L3025/L4248)
RBACData::ExpandPermissions: Expanded: 1017                                         L4873  (denied: 1 id)
```

Effective set = 699 − 1 = **698 ids, bot ids 1000–1016 (17)** — exactly "all 18 minus 1017". The client
agrees: `.bots zzz` now lists **18** entries, `bots strategy` gone
(`assets/B-bots-help-full-frame-1280x720-crop.png`):

```
### USAGE: .bots ...
Possible subcommands:
- bots chromietime / create / dungeon / gear / goal / invite / list / login / logout /
  lootscale / position / problems / rotation / save / scaling / sim ... / spec / teleport
```

So the `(1,1004,1,-1)` grant changes nothing (1004 arrives through role 192 anyway) and the one deny
removes exactly one node. The link expansion is *not* incomplete: the granted expansion still carries
all 18 ids — the deny is subtracted from a complete set.

## The cache probe (`(b)`: is there a per-session cache, and can it shrink the set?)

RBAC data is **loaded once per world socket** (`WorldSocket.cpp:852` → `LoadPermissionsAsync`) and then
cached on the `WorldSession`; a *character* logout/login reuses the same session and never reloads.
Measured, with the log's own counts:

| event | `LoadPermissions [AccountId: 1,` lines |
|---|---|
| login A1 (socket 1) | 1 |
| `/logout` → shot `C-character-select-after-logout.png` → `enter-world` (same socket) | **still 1** |
| `client.sh restart` + launch + enter-world (socket 2) | 2 |
| `client.sh restart` + launch + enter-world (socket 3) | 3 |

The stale-set proof: with the session that had 1017 denied still open, the two
`rbac_account_permissions` rows were **deleted**, then the character was logged out and back in (same
socket). The session kept its cached set — `.bots strategy` was **still refused** (the reply is the
`.bots` node's subcommand list, `bots strategy` absent from the tail; `assets/D-stale-bots-strategy-still-denied.png`)
and no new `LoadPermissions` line appeared (still 3).

Invalidating server-side (`.reload rbac` → `World::ReloadRBAC()` → `WorldSession::InvalidateRBACData()`,
a *passive* invalidation re-loaded at the next `HasPermission`, `WorldSession.cpp:1501`):

```
> reload rbac
Loaded 714 permission definitions, 698 linked permissions and 4 default permissions in 1 ms
World::ReloadRBAC()
```

then `.bots strategy` from the client reaches the `bots strategy` **node** and answers with its own
(empty) usage string — permitted again:

```
RBAC data reloaded.
### USAGE: .bots strategy ...
There is no detailed usage information associated with 'bots strategy'.
...
```

(`assets/E-after-reload-bots-strategy-permitted.png`; note the denied form names `.bots`, the permitted
form names `.bots strategy` — that is the `IsInvokerVisible` gate in `ChatCommandNode`.) The reload
produced the fourth account-1 load, L6126/L6128/L6129: granted 699 ids (18 bot ids), revoked empty —
i.e. after the reload the effective set is complete again, matching the deleted rows.

## Verdict

* **(a) link expansion (`RBACData::CalculateNewPermissions` → `ExpandPermissions`) is incomplete —
  REFUTED.** Every login produced a linked closure of **699 ids including all 18 bot ids 1000–1017**;
  the four account-1 granted lines are byte-for-byte identical. There is no missing id to name.
* **(b) a per-session cache — CONFIRMED as a mechanism, REFUTED as the cause of a small set.** The RBAC
  set *is* cached: it is built once per world socket (`WorldSocket.cpp:852`) and survives
  character logouts/logins; it changes only on a new socket or `.reload rbac` (measured above, incl. a
  stale deny surviving a DB delete + character relogin). But a fresh load always yields the complete
  18/18 set — the cache can *delay* a change, it never *shrinks* the set, and both logins of arm A
  showed the same 18/18.
* **(c) the logger's severity / an observation artifact — CONFIRMED, this is the whole story.** The
  `rbac` logger was undefined, so it inherited `Logger.root=5` (Error) and every DEBUG line was dropped
  (`Logger.rbac=2,Console Server` is what makes the set visible at all). The client's evidence was a
  chat frame holding ~13 of ~22 printed lines: the default frame shows a *window* of the list, and
  rbac303's two screenshots are exactly the head window and the tail window of the same 19-entry list.
  The one genuinely denied id in their test state was 1017 (`bots strategy`), which the deny row
  removes — reproduced here as arm B (18 entries).

Carry-forward observations (not bugs fixed here):

* `WorldSession::HasPermission` logs neither the permission id nor the result (`WorldSession.cpp:1504`
  prints only account/name/realm), so a Debug-level `rbac` logger answers "what is the set"
  (`ExpandPermissions`) but not "which check decided". At `Logger.rbac=2` the `HasPermission` line also
  floods the log (~6k lines in ~15 min here); the useful lines are the two `ExpandPermissions` lines per
  load.
* `.reload rbac` is passive and logs the reload of the *tables* only; a session's set changes at its
  next `HasPermission`. `.bots` help visibility is `IsInvokerVisible` (`ChatCommand.cpp`
  `FilteredCommandListIterator`), so the deny row shows up as a *missing subcommand*.

## Raw material

* Slice logs: `stacks/active/rbac313/logs/worldserver/Server.log` (6141 lines / 430 KB at the end of the
  run; the four account-1 loads are L3023/L3025-6, L4246/L4248-9, L4870/L4872-3, L6126/L6128-9).
* Screenshots committed here as `assets/`; the full-size grabs lived in the reaped stack's
  `client-evidence/`: `20261002-164641-A1-bots-help.png`, `20261002-164711-A1-bots-help-top.png`,
  `20261002-164733-A1-bots-help-400.png`, `20261002-165008-A2-bots-help.png`,
  `20261002-165121-B-bots-help.png`, `20261002-165255-C-charlist-after-logout.png`,
  `20261002-165324-D-cache-stale-bots-strategy.png`, `20261002-165343-E-reload-bots-strategy.png`.
