# The winner of the borderless A/B (`slice/borderless`): the game's own maximized-window mode.
#
# 1. The client's config, stacks/<slice>/client/_retail_/WTF/Config.wtf - one line (the client rewrites
#    this file itself, so a running client must be stopped first):
#
# -SET GxMaximize "0"
# +SET GxMaximize "1"
#
#    (unchanged: SET gxWindow "1", SET gxResolution "1280x720")
#
# 2. The stack writer that produces the *captioned* state for every new slice, stack.sh:478 - the
#    lowercase `gxMaximize` here is a second, case-different key that wins (the client keeps the last):
#
# -        for kv in gxWindow:1 gxMaximize:0 gxResolution:$CLIENT_RESOLUTION maxFPS:30 maxFPSBk:30 \
# +        for kv in gxWindow:1 gxMaximize:1 gxResolution:$CLIENT_RESOLUTION maxFPS:30 maxFPSBk:30 \
#
# Measured effect (sway mode, 1280x720 output): window 1228x720 with a 30-row Wine caption and a
# 1220x686 game client area -> after: 1280x720 at 0,0, caption and frame off the screen edges,
# `./client.sh <slice> geometry` = exact, vkd3d `Creating swapchain (1280 x 720)`.
# Evidence: stacks/borderless/client-evidence/20260929-190204-final-shipped-config-gxMaximize1.png
# (and armG/armI captures), with the full A/B in doc/client-slice/borderless-window-ab.md.
#
# NOT the levers, measured and recorded in the same document: `Decorated=N` (arm C - winex11-only, no
# effect under winewayland), `gxWindow "0"` (arm F - the client kept the value but stayed windowed),
# the sway rules themselves (arm A/B1/B2 - the caption is Wine's, inside the toplevel).
