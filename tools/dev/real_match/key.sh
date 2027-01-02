#!/bin/bash
# key.sh KEY...: into the hidden PES only
D=$(cat $PES_REAL_WORK/display); for k in "$@"; do case $k in s[0-9]*) sleep ${k#s};; *) DISPLAY=$D xdotool keydown $k; sleep 0.12; DISPLAY=$D xdotool keyup $k; sleep 0.5;; esac; done
