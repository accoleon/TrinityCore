# Slice `convfactorrecheck` - the UI->screen conversion's live acceptance, re-run on the fixed addon (2026-09-30)

**Verdict: PASSES.** With `screenScale()` reading `GetPhysicalScreenSize()` first, `/wth queue 12` on
this headless client prints

```
[WTH] queue: UI->screen factor=0.9375 (UIParent:GetHeight()=768 / screen height 720 via GetPhysicalScreenSize())
```

and its cursor oracle now agrees with the pointer **exactly** at both known points: pointer X(900,600) ->
oracle screen `(900.0,600.0)`, pointer X(400,200) -> oracle screen `(400.0,200.0)`.

This is the same client image and the same measurement shape as slice `convfactorcheck`
(`docs/evidence/convfactorcheck/EVIDENCE.md`), where the pre-fix order printed `factor=1.0000` and the
oracle claimed `(960.0,640.0)` / `(426.7,213.3)` - the pair was 1.066667 = 768/720 too large at both
points. Nothing else changed: no addon edit here, no config edit, no slice-tree source change.

## What ran

Slice `convfactorrecheck` (branch `slice/convfactorrecheck` off `bots`), `--with-client
--client-display headless`, `CLIENT_RESOLUTION=1280x720`, no code change. The addon installed into the
client is the current root-tree harness, byte-identical to the fixed source over the whole tree:

```
diff -q tools/client-testing/addons/WowTestHarness/Modules/LFG.lua \
        stacks/convfactorrecheck/client/_retail_/Interface/AddOns/WowTestHarness/Modules/LFG.lua
-> identical; the installed file carries `local src = "GetPhysicalScreenSize()"` (LFG.lua:628)
```

The chat frame was widened and raised **from the client console, not by editing the addon**, so the long
lines are not clipped by the action bars (`Modules/LFG.lua` unchanged):

```
/run ChatFrame1:ClearAllPoints(); ChatFrame1:SetPoint("BOTTOMLEFT",0,250); ChatFrame1:SetWidth(1256); ChatFrame1:SetHeight(300)
```

## 1. The conversion line, verbatim

```
[WTH] queue: UI->screen factor=0.9375 (UIParent:GetHeight()=768 / screen height 720 via GetPhysicalScreenSize())
```

Both inputs are unchanged from the pre-fix run (`UIParent:GetHeight()` = 768, the render = 720); only the
**source** moved, from `GetScreenHeight()` (which on this client returns 768 - the screen in UI units,
i.e. UIParent's own size) to `GetPhysicalScreenSize()` (= 1280x720, the render `xdotool` and a capture
address). The factor is the acceptance value `0.9375 = 720/768`.

## 2. The known-point cross-check (the acceptance)

`xdotool mousemove --sync X Y` inside the client container, position read back with
`xdotool getmouselocation` before and after each run (it stayed put), then `/wth queue 12` + screenshot:

**Pointer at X(900,600)** (`20260930-073040-fixed-oracle-900-600.png`):

```
[WTH] queue: cursor oracle: GetCursorPosition()=960.0,128.0 UI -> 900.0,600.0 screen; move the pointer to a known point and re-run - the two must agree (the y is flipped: UI y is bottom-up)
```

**Pointer at X(400,200)** (`20260930-073050-fixed-oracle-400-200.png`):

```
[WTH] queue: cursor oracle: GetCursorPosition()=426.7,554.7 UI -> 400.0,200.0 screen; move the pointer to a known point and re-run - the two must agree (the y is flipped: UI y is bottom-up)
```

| pointer moved to (X screen px) | client's own UI read | oracle's "screen" | required |
|---|---|---|---|
| X(900,600) | UI(960.0,128.0) | **(900.0,600.0)** | (900.0,600.0) - exact |
| X(400,200) | UI(426.7,554.7) | **(400.0,200.0)** | (400.0,200.0) - exact |

The UI reads are identical to the pre-fix run (`x = X/0.9375`, `y = 768 - Y/0.9375`), so the pointer
mapping did not move between the two slices - only the conversion applied to it did.

The button row the same run reports, now in the clickable space (`factor=0.9375`):

```
[WTH] queue: ScenarioQueueFrameFindGroupButton -> ScenarioQueueFrameFindGroupButton [Button] text="Find Group" checked= enabled=true shown=true screen=398,455-525,476  centre=462,465 factor=0.9375
```

(Pre-fix the same row read `screen=425,486-560,508  centre=493,497 factor=1.0000`; `462,465` is the
`493,497` pair at 0.9375, and `462,465` is where a driver must click.)

## 3. The client's own numbers (unchanged between the two slices)

`/wth bar info` in the same frame (`20260930-073102-fixed-geom.png`):

```
[WTH] bar: on, 26 cells at 0,0, 0.25s, seq=114
[WTH] geometry: screen 1365.333x768.000, physical 1280x720, ui units per screen px = 1.066667 (cells are laid out on it)
[WTH] client ui scale cvar: useUiScale=0 uiScale=1.00000 (the bar ignores it: ignoreParentScale + scale 1)
```

`./client.sh convfactorrecheck geometry` (verdict unchanged, same window as the pre-fix slice):

```
=== client window geometry (display mode headless, expected client area 1280x720) ===
  window   : 1280x705 at 0,0  floating=''  decorations=False
  screen   : 1280x720 (compositor output / X screen)
  expected : 1280x720
  ok   width_is_expected
  FAIL size_is_expected
  ok   origin_is_0_0
  ok   undecorated_measured
  ok   screen_is_expected
  ok   client_reports_expected
  skew     : [0, 0] (add to a client-area coordinate to get the screen coordinate)
  verdict  : exact - captures and absolute clicks are trustworthy
```

So the 768-versus-720 question is answered the same way as before, with the fixed source naming the 720:
`UIParent`/`GetScreenWidth()`-`GetScreenHeight()` = 1365.333x768.000 UI units (the UI space),
`GetPhysicalScreenSize()` = 1280x720 (the render) - and the oracle now converts between them correctly.

## 4. The shipped change did not break the existing test

`lua5.1 tools/client-testing/lfg-rect-selftest.lua` on the changed module: 11 checks ok, ending
`selftest: ok`. Case 1 (`GetScreenHeight()` stubbed, no physical API) now takes the fallback branch and
still names its source; case 2 (physical only) takes the new primary branch - both produce
`factor=0.9375` for the 768-unit UIParent, which is why the reordering is invisible to that test and was
only visible on a live client whose `GetScreenHeight()` returns UIParent's own height.

## 5. Scope

Nothing was changed here: no file in the slice worktree except this evidence file, no addon edit, no
`worldserver.conf` edit, and no root-tree write. The screenshots are kept with the slice's logs
(`stacks/convfactorrecheck-logs-<stamp>/client-evidence/`): `20260930-073040-fixed-oracle-900-600.png`,
`20260930-073050-fixed-oracle-400-200.png`, `20260930-073102-fixed-geom.png`.
