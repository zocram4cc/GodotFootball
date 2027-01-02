#!/bin/bash
# PES hidden: headless compositor, own prefix and saves, the PES folder under a throw-away layer. No sound: no Pulse, no PipeWire, no /dev/snd.
H=$PES_REAL_WORK; export PULSE_SERVER=unix:/nonexistent PIPEWIRE_REMOTE=/nonexistent WINEDEBUG=${WD:--all}; unset WAYLAND_DISPLAY; rm -f $H/display $H/env
exec gamescope --backend headless -w 1984 -h 1144 -W 1984 -H 1144 -r 60 -- bwrap --dev-bind / / --tmpfs /dev/snd --overlay-src $PES21_ROOT --tmp-overlay $PES21_ROOT --bind $H/KONAMI $HOME/Documents/KONAMI --setenv WINEPREFIX $H/pfx --chdir $PES21_ROOT -- bash -c "echo \$DISPLAY > $H/display; env | grep -i gamescope > $H/env; exec wine $*"
