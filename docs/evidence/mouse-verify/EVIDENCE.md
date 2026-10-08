# Agent-driven MOUSE on the X-free client: verified (slice `mouse-verify`, 2026-10-04)

Question: can an agent drive the container-local, headless sway client with a **real mouse** (absolute
warp + button), and which mechanism is required? Result: **yes, and none of the optional mechanisms is
required** - the restored tooling's `swaymsg seat - cursor set` warp is adopted by wine exactly, so
`client.sh move/click` place the client's own cursor and activate enabled controls. `no-relptr.so`
(and `rawMouseEnable 0`) is not needed for that behaviour, though the shim does exactly what it claims
at the protocol level.

* slice: `mouse-verify` (`wow_stack op=new slice=mouse-verify bots=1 withClient=true launch=true`)
* branch: `slice/mouse-verify`, from `bots` @ `27b67ddceb`
* binary banner: `TrinityCore rev. 27b67ddceb31 2026-10-04 11:15:42 -0700 (bots branch)`
* client display: one container-local headless sway (`WLR_BACKENDS=headless`), 1280x720, undecorated
  and exactly at 0,0 - every pointer op below printed the geometry gate line
  `geometry : undecorated and exactly 1280x720 at 0,0 - coordinates are exact`
* client tree: `stacks/active/mouse-verify/client/**` (Config.wtf, `client-state/wayland-trace.log`)

## The oracle

`GetCursorPosition()` is the client's own cursor (win32/UI space). Printed with a short one-liner (the
long `/wth queue` oracle line wraps and is obscured by the action bars; `/chatlog` produced no
`WoWChatLog.txt` on this client, so the read-back is a cropped screenshot):

```bash
O='/run print("CURORACLE "..string.format("%.1f %.1f", GetCursorPosition()))'
./client.sh mouse-verify move <X> <Y>
./client.sh mouse-verify type "$O"
./client.sh mouse-verify shot --name <label>     # then crop the chat area and read it
```

Conversion (measured by the harness, factor `0.9375 = 720/768`, UI y bottom-up):

    screen_x = UI_x * 0.9375            screen_y = (768 - UI_y) * 0.9375

Every `CURORACLE` read-back below is exact to the 0.1 UI unit (= 0.094 screen px), so the conversion
round-trips to the commanded integer coordinate.

## Arm 1 - baseline, shim OFF (the arm item 326 reported as failing)

No `CLIENT_NO_RELPTR`; `./client.sh mouse-verify enter-world` (its `key Return` fallback was not used
here - the character screen click below is the click arm for that).

| command | `CURORACLE` read-back | screen | commanded |
|---|---|---|---|
| `move 640 400` | `CURORACLE 682.7 341.3` | `640.0,400.0` | 640,400 - **exact** |
| `move 200 600` | `CURORACLE 213.3 128.0` | `200.0,600.0` | 200,600 - **exact** |
| `move 1000 200` | `CURORACLE 1066.7 554.7` | `1000.0,200.0` | 1000,200 - **exact** |
| `move 500 360` | `CURORACLE 533.3 384.0` | `500.0,360.0` | 500,360 - **exact** |

(`02-baseline-oracle-4-warps.png` holds all four lines; `01-baseline-oracle-640x400.png` the first.)

**UI clicks, baseline.** `key i` opened the Dungeon Finder; `./client.sh mouse-verify type '/wth queue'`
reported `ScenarioQueueFrameFindGroupButton ... screen=343,485-513,505 centre=428,495 factor=0.9375`,
so:

```bash
./client.sh mouse-verify click 428 495
```

worldserver log (`logs/worldserver/Server.log`):

```
15957:CMSG_DF_JOIN [Player: Amelia Player-1-00000002, Account: 1] roles: 8, Dungeons: 1
15965:Player-1-00000002 joined (player), Members: Amelia. Dungeons (1): 258
```

The character screen (control that never worked in item 326):

```bash
./client.sh mouse-verify type '/camp'          # -> character list (screenshot 05)
./client.sh mouse-verify click 640 650         # Enter World, red button
```

```
characters: guid 2 Amelia online 1  (5 s after the click; shot 06 shows the world)
```

`key i` toggled the finder open/closed; the popup item click `click 450 277` switched
`Type:` from *Random Classic Dungeon* to *Specific Dungeons* (shots 08/09) - another enabled-control
activation with a state oracle.

**Camera drag, baseline** (DF closed, world visible: shots 13 `world2|world3`):

```bash
./client.sh mouse-verify button right press
./client.sh mouse-verify move 300 300; move 900 520; move 400 240; move 1150 350; move 350 450
./client.sh mouse-verify button right release
```

```
ambient pair (no input, 2 s apart):  magick compare -metric AE  ->  324.439 (0.000352039)
drag pair                          : magick compare -metric AE  -> 3786.63 (0.00410876)
cropped to the 3D region (760x560+520+40):
ambient -> 323.337 (0.000759721)   drag -> 1606.21 (0.00377399)
```

Drag = 11.7x the ambient floor full-frame (5.0x cropped); the before/after montage shows the NPC and
ground shift and the minimap arrow re-orient. (An earlier take at 13:20 with the Dungeon Finder panel
still open read 1601.97 vs 332.135 - the panel absorbs most of a drag, which is why that one is not
the headline number.)

**Row click (step 4b detail).** `click 350 405` on *The Nexus* produced the game's own disabled-row
tooltip `You may not queue for this dungeon. You do not meet the requirements for this dungeon.`
(shot 10) - the press is delivered to the row widget. A *selectable* row could not be isolated on this
character: the worldserver logged `Amelia: 1417 dungeon(s) locked by a Chromie Time timeline outside
its era (era 'cata', record 5, mask 0x9), so the Dungeon Finder greys them out`, and the list cannot be
scrolled (the restored fifo vocabulary is `move`/`move_abs`/`button`/`frame`/`sleep`/`key`/`quit` -
**no wheel/axis op**, and scrollbar drags did not move it). The join went through with the ticked
dungeon regardless (see the mode switch: `Dungeons (1): 258` -> `14`).

## Arm 2 - the shim arm (`CLIENT_NO_RELPTR=1`)

```bash
export CLIENT_NO_RELPTR=1
./client.sh mouse-verify restart
./client.sh mouse-verify launch --wait 200      # -> "logged in - ... at the character list"
```

`cx` adds `-e LD_PRELOAD=/usr/lib/x86_64-linux-gnu/no-relptr.so` to every `docker exec`, which is how
the wine launch gets the shim (the container image carries it:
`-rwxr-xr-x 1 root root 15928 Oct  4 20:12 /usr/lib/x86_64-linux-gnu/no-relptr.so`).

| command | `CURORACLE` read-back | screen | commanded |
|---|---|---|---|
| `move 300 200` | `CURORACLE 320.0 554.7` | `300.0,200.0` | 300,200 - **exact** |
| `move 900 500` | `CURORACLE 960.0 234.7` | `900.0,500.0` | 900,500 - **exact** |

(shot 03.) Character screen: `click 640 650` -> `Amelia online 1`. Dungeon Finder: `click 392 499`
(`Find Group` from the shim-arm panel, shot 12) ->

```
16779:CMSG_DF_JOIN [Player: Amelia Player-1-00000002, Account: 1] roles: 8, Dungeons: 1
```

Camera drag (same sequence as arm 1, DF closed):

```
ambient pair: magick compare -metric AE ->   346.831 (0.000376336)
drag pair   : magick compare -metric AE -> 10941.4   (0.0118722)      # 31.5x the floor
```

**Trace.** Because `cx` does not forward the host environment, the trace launch set `WAYLAND_DEBUG=1`
inside the container (`stacks/active/mouse-verify/client-state/launch-trace.sh`, run through
`./client.sh mouse-verify exec 'bash /state/launch-trace.sh'`, stderr -> `/state/wayland-trace.log`):

```
worldserver-visible fact: 2 x set_title("World of Warcraft")  -> the game process is in the trace

BASELINE (no shim, /tmp/baseline-trace.log):
  get_relative_pointer               -> 2
  zwp_relative_pointer_manager_v1    -> 33
  [2525631.731] {winewayland} wl_registry#2.global(15, "zwp_relative_pointer_manager_v1", 1)
  [2525631.732] {winewayland}  -> wl_registry#2.bind(15, "zwp_relative_pointer_manager_v1", 1, new id [unknown]#10)
  [2525631.863] {winewayland}  -> zwp_relative_pointer_manager_v1#10.get_relative_pointer(new id zwp_relative_pointer_v1#26, wl_pointer#25)
  confine_pointer -> 0     lock_pointer -> 1

SHIM (CLIENT_NO_RELPTR=1, client-state/wayland-trace.log):
  get_relative_pointer               -> 0
  bind(15,                           -> 0
  zwp_relative_pointer_manager_v1    -> 28   (every line is an incoming wl_registry.global advertisement, dropped by the shim)
  [2614282.403] {winewayland} wl_registry#2.global(15, "zwp_relative_pointer_manager_v1", 1)
  confine_pointer -> 0
```

Full greps: `14-wayland-trace-greps.txt`.

## Arm 3 - CVar arm (`rawMouseEnable 0`, no shim)

`launch` never sets these, so they were written into the slice's own `client/_retail_/WTF/Config.wtf`:

```
SET mouseSpeed "1.000000"
SET rawMouseEnable "0"
SET rawMouseAccelerationEnable "0"
```

After a restart + plain launch (no `CLIENT_NO_RELPTR`), the client reports the CVar back:

```
CVAR rawMouseEnable=0 accel=nil mouseSpeed=1.000000
```

so `rawMouseEnable` **is** a real 12.1 CVar and took the value, while `rawMouseAccelerationEnable` is
**not** a CVar in this client (`nil`). Behaviour with it set, shim OFF:

| command | read-back | screen | commanded |
|---|---|---|---|
| `move 200 600` | `CURORACLE 213.3 128.0` | `200.0,600.0` | 200,600 - **exact** |

and the character-screen `click 640 650` entered the world (`Amelia online 1`, shot 04). This is
byte-identical to the arm-1 baseline, which had no raw-mouse CVar set at all - so the CVar is neither
necessary nor sufficient to explain the behaviour; the restored warp path is the mechanism.

## Arm 4 - isolation (unchanged, quoted)

Inside the client container:

```
$ ls /dev/input                -> No such file or directory
$ ls /run/udev                 -> No such file or directory
$ ls -l /dev/uinput            -> No such file or directory
$ fuser -v /dev/input/event*   -> Specified filename /dev/input/event* does not exist.
$ ls /proc/self/ns             -> cgroup ipc mnt net pid pid_for_children time time_for_children user uts   (no `input`)
$ swaymsg -t get_inputs        -> [ wlr_virtual_pointer_v1 (pointer), wlr_virtual_keyboard_v1 (keyboard) ]   (nothing else)
$ swaymsg -t get_seats         -> seat0 capabilities 3, devices = the two wlr_virtual_* objects above
```

Host side (`docker inspect wow-mouse-verify-client`):

```
Devices=null   DeviceRequests=[{"Driver":"cdi","Count":0,"DeviceIDs":["nvidia.com/gpu=all"],...}]
Mounts: client -> /game, client-prefix -> /prefix, client-state -> /state,
        etc/sway/config -> /etc/sway/config, proton-cachyos-slr -> /usr/share/steam/...:ro
```

No `/dev/input`, no `/run/udev`, no uinput, no `input` namespace, no host wayland socket and no host
input device: the seat's capability comes only from the container's own persistent
`client-inputd` objects. Isolation is preserved.

## Verdicts

| question | verdict | evidence |
|---|---|---|
| Is an absolute warp adopted by the client? | **YES, exactly** (7 warps, 7 exact read-backs) in every arm | arms 1-3 |
| Does a UI click activate an enabled control? | **YES** | Enter World -> `Amelia online 1` (arms 1,2,3); `Find Group` -> `CMSG_DF_JOIN ... roles: 8, Dungeons: 1` (arms 1,2); dropdown item -> `Type: Specific Dungeons` |
| Does the right-button drag still turn the camera? | **YES** | drag AE 3786.63 vs ambient 324.439 (baseline), 10941.4 vs 346.831 (shim) |
| Is the CVar alone sufficient / required? | **Not required** - the warp lands with `rawMouseEnable=0` and equally without any raw-mouse CVar; `rawMouseAccelerationEnable` does not exist in 12.1 | arm 3 vs arm 1 |
| Is `no-relptr.so` required for the behaviour? | **No.** It is *effective* (baseline binds `zwp_relative_pointer_manager_v1` + `get_relative_pointer`, shim: 0 of each) but the baseline adopts absolute motion anyway | arm 2 trace |
| Is input isolation preserved? | **YES** | arm 4 |

## Reconciliation with item 326

Item 326 measured that an absolute target never landed (`move_abs 640 650` read back (900,581)) and
concluded the client cursor is delta-driven because winewayland creates a `zwp_relative_pointer_v1`.
That is **not reproduced** with the restored tooling: the baseline trace still creates the relative
pointer (`get_relative_pointer` x2, `lock_pointer` x1) yet the client's cursor follows the absolute
warp to the pixel. The two runs differ in the *delivery path*: item 326 drove `zwlr_virtual_pointer_v1
motion_absolute` through the since-deleted daemon fifo, while the restored `client.sh move` uses
`swaymsg seat - cursor set X Y` (the compositor warps its own seat pointer, and the restored
`client-inputd` holds a persistent `zwlr_virtual_pointer_v1` on the same seat). So the earlier
"absolute is delivered as a relative delta" reading was a property of the old `move_abs` path, not of
winewayland's absolute path as such. The practical consequence for item 326 and its dependents
(the LFG click oracles): **`client.sh click X Y` works on this path now**, and its only residual
limits are UI-layout drift (the Dungeon Finder panel moved ~15-45 px between states, so read the rect
from `/wth queue` before clicking) and the missing wheel/axis op for scrolling lists.

## Evidence files

`01`-`04` cursor-oracle and CVar read-backs; `05`/`06` character-screen click before/after; `07`-`12`
Dungeon Finder rects, dropdown, specific mode, disabled-row tooltip, ready dialog, shim panel; `13`
drag before/after montage; `14` the trace greps. All captures were cropped from `grim` shots of the
1280x720 output.

## Reproduce (short)

```bash
wow_stack op=new slice=mouse-verify bots=1 withClient=true launch=true
./client.sh mouse-verify enter-world
./client.sh mouse-verify move 200 600
./client.sh mouse-verify type '/run print("CURORACLE "..string.format("%.1f %.1f", GetCursorPosition()))'
./client.sh mouse-verify shot --name oracle        # read the chat area: expect 213.3 128.0
./client.sh mouse-verify key i                      # Dungeon Finder
./client.sh mouse-verify type '/wth queue'          # rects -> click the reported Find Group centre
# shim arm: export CLIENT_NO_RELPTR=1 before restart+launch; trace via launch-trace.sh (WAYLAND_DEBUG=1)
```
