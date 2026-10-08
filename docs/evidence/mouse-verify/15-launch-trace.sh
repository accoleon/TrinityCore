#!/bin/bash
# Relaunch the game with WAYLAND_DEBUG=1 so the trace lands in /state/wayland-trace.log.
# Run through ./client.sh <slice> exec (cx adds LD_PRELOAD when CLIENT_NO_RELPTR=1 is exported).
cd /game/_retail_ || exit 1
rm -f /state/wayland-trace.log
nohup setpriv --reuid=1000 --regid=1000 --clear-groups \
    env WAYLAND_DEBUG=1 \
    /usr/share/steam/compatibilitytools.d/proton-cachyos-slr/files/bin/wine \
    'Burralis Game Launcher.exe' --portal 127.0.0.1 </dev/null >/state/wayland-trace.log 2>&1 &
echo "trace launch started (pid $!)"
